#!/usr/bin/env python3
"""
Atomiswave ROM Unpack / Pack

Scripts para desempaquetar completamente los ROMs de juegos Atomiswave
hasta los archivos individuales del filesystem G1ROM, y para reempaquetar
todo de vuelta a un ZIP listo para probar en un emulador.

Juegos soportados:
    - kofxi  (The King of Fighters XI)      - Type 2 board, key=0xd3
    - kofnw  (The King of Fighters NeoWave) - Type 1 board, key=0x99
    - ngbc   (NeoGeo Battle Coliseum)       - Type 2 board, key=0xa0

Uso:
    python3 src/unpack.py                          Desempacar KOFXI (default)
    python3 src/unpack.py unpack -g kofnw          Desempacar KOF NeoWave
    python3 src/unpack.py unpack -g ngbc            Desempacar NGBC
    python3 src/unpack.py pack -g kofnw             Empacar KOF NeoWave
    python3 src/unpack.py pack -g ngbc -o mi.zip    Empacar NGBC
"""

import argparse
import hashlib
import os
import sys
import zipfile
import time

import g1rom_fs


def _get_game_config(game_id):
    """Retorna (RomClass, ROM_FILES, KEY, MPR_MROM_FILES, MPR_MROM_SIZE, HW_GAP_BOUNDARIES, default_zip)."""
    if game_id == 'kofxi':
        from kofxi_tool import KofxiRom, KOFXI_ROM_FILES, KOFXI_KEY
        from g1rom_fs import MPR_MROM_FILES, MPR_MROM_SIZE
        return (KofxiRom, KOFXI_ROM_FILES, KOFXI_KEY,
                MPR_MROM_FILES, MPR_MROM_SIZE,
                [0x06000000, 0x0C000000], 'kofxi_mod.zip')
    elif game_id == 'kofnw':
        from kofnw_tool import (KofnwRom, KOFNW_ROM_FILES, KOFNW_KEY,
                                KOFNW_MPR_MROM_FILES, KOFNW_MPR_MROM_SIZE,
                                KOFNW_HW_GAP_BOUNDARIES)
        return (KofnwRom, KOFNW_ROM_FILES, KOFNW_KEY,
                KOFNW_MPR_MROM_FILES, KOFNW_MPR_MROM_SIZE,
                KOFNW_HW_GAP_BOUNDARIES, 'kofnw_mod.zip')
    elif game_id == 'ngbc':
        from ngbc_tool import (NgbcRom, NGBC_ROM_FILES, NGBC_KEY,
                               NGBC_MPR_MROM_FILES, NGBC_MPR_MROM_SIZE,
                               NGBC_HW_GAP_BOUNDARIES)
        return (NgbcRom, NGBC_ROM_FILES, NGBC_KEY,
                NGBC_MPR_MROM_FILES, NGBC_MPR_MROM_SIZE,
                NGBC_HW_GAP_BOUNDARIES, 'ngbc_mod.zip')
    else:
        raise ValueError(f"Juego desconocido: {game_id}")


def _file_hash(path: str) -> str:
    """SHA-256 hash de un archivo. Retorna '' si no existe."""
    if not os.path.isfile(path):
        return ""
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def unpack(rom_dir: str, work_dir: str, game_id: str = 'kofxi'):
    """Pipeline completo de desempaquetado.

    1. Desencripta los ROMs de Atomiswave → archivos .dec
    2. Construye buffer MPR desde .dec
    3. Parsea G1ROM filesystem
    4. Extrae todos los archivos del filesystem
    """
    t0 = time.time()

    RomClass, ROM_FILES, KEY, MPR_FILES, MPR_SIZE, HW_GAPS, _ = _get_game_config(game_id)

    dec_dir = os.path.join(work_dir, "decrypted")
    fs_dir = os.path.join(work_dir, "fs_extracted")

    # Paso 1: Cargar y desencriptar
    print("=" * 60)
    print(f"PASO 1/3: Desencriptar ROMs de Atomiswave ({game_id.upper()})")
    print("=" * 60)
    rom = RomClass(rom_dir)
    if not rom.load():
        print("ERROR: No se pudieron cargar los archivos ROM")
        print(f"Asegúrate de que los archivos ROM estén en: {rom_dir}")
        return False

    rom.decrypt_all(dec_dir)

    # Paso 2: Construir buffer MPR y parsear filesystem
    print(f"\n{'=' * 60}")
    print("PASO 2/3: Parsear G1ROM filesystem")
    print("=" * 60)
    mpr_data = g1rom_fs.build_mpr_data_from_decrypted(
        dec_dir, mrom_files=MPR_FILES, mrom_size=MPR_SIZE)
    fs = g1rom_fs.parse_filesystem(mpr_data, verbose=False)
    file_count = len([e for e in fs.entries if not e.is_dir])
    print(f"  Filesystem: {fs.entry_count} entradas, {file_count} archivos")

    # Paso 3: Extraer archivos
    print(f"\n{'=' * 60}")
    print("PASO 3/3: Extraer archivos del filesystem")
    print("=" * 60)
    count = g1rom_fs.extract_all(fs, fs_dir)

    elapsed = time.time() - t0
    print(f"\n{'=' * 60}")
    print(f"DESEMPAQUETADO COMPLETO ({elapsed:.0f}s)")
    print(f"{'=' * 60}")
    print(f"  Archivos desencriptados: {dec_dir}")
    print(f"  Archivos del filesystem: {fs_dir}")
    print(f"  Total archivos extraídos: {count}")
    print(f"\nAhora puedes modificar los archivos en {fs_dir}/")
    print(f"Cuando termines, ejecuta:  python3 src/unpack.py pack")
    return True


def pack(rom_dir: str, work_dir: str, output_zip: str, game_id: str = 'kofxi'):
    """Pipeline completo de empaquetado.

    1. Carga archivos originales para referencia
    2. Construye buffer MPR original desde .dec
    3. Parsea G1ROM filesystem original
    4. Reempaqueta archivos extraídos (posiblemente modificados) → buffer MPR
    5. Divide buffer MPR en archivos .dec
    6. Encripta archivos .dec → ROMs de Atomiswave
    7. Empaqueta todo en un ZIP
    """
    t0 = time.time()

    RomClass, ROM_FILES, KEY, MPR_FILES, MPR_SIZE, HW_GAPS, _ = _get_game_config(game_id)

    dec_dir = os.path.join(work_dir, "decrypted")
    fs_dir = os.path.join(work_dir, "fs_extracted")
    repacked_dec_dir = os.path.join(work_dir, "repacked_dec")
    repacked_enc_dir = os.path.join(work_dir, "repacked_enc")

    if not os.path.isdir(fs_dir):
        print(f"ERROR: No se encontró el directorio de archivos extraídos: {fs_dir}")
        print("Ejecuta primero: python3 src/unpack.py")
        return False

    if not os.path.isdir(dec_dir):
        print(f"ERROR: No se encontró el directorio de archivos desencriptados: {dec_dir}")
        print("Ejecuta primero: python3 src/unpack.py")
        return False

    # Paso 1: Cargar ROMs originales (para el crypto engine y EPR)
    print("=" * 60)
    print(f"PASO 1/5: Cargar ROMs originales ({game_id.upper()})")
    print("=" * 60)
    rom = RomClass(rom_dir)
    if not rom.load():
        print("ERROR: No se pudieron cargar los archivos ROM originales")
        return False

    # Paso 2: Construir MPR original y parsear filesystem
    print(f"\n{'=' * 60}")
    print("PASO 2/5: Parsear G1ROM filesystem original")
    print("=" * 60)
    mpr_data = g1rom_fs.build_mpr_data_from_decrypted(
        dec_dir, mrom_files=MPR_FILES, mrom_size=MPR_SIZE)
    fs = g1rom_fs.parse_filesystem(mpr_data, verbose=False)
    print(f"  Filesystem original: {fs.entry_count} entradas")

    # Paso 3: Reempaquetar
    print(f"\n{'=' * 60}")
    print("PASO 3/5: Reempaquetar archivos al buffer MPR")
    print("=" * 60)
    repacked_mpr = g1rom_fs.repack(fs_dir, fs, hw_gap_boundaries=HW_GAPS)
    print(f"  Buffer MPR reempaquetado: {len(repacked_mpr):,} bytes")

    # Paso 4: Dividir y guardar .dec
    print(f"\n{'=' * 60}")
    print("PASO 4/5: Escribir archivos .dec reempaquetados")
    print("=" * 60)
    g1rom_fs.write_mpr_data_to_decrypted(
        repacked_mpr, repacked_dec_dir, mrom_files=MPR_FILES, mrom_size=MPR_SIZE)

    # Copiar EPR desencriptado (no pasa por G1ROM)
    epr_spec = ROM_FILES[0]
    epr_src = os.path.join(dec_dir, epr_spec.name + ".dec")
    epr_dst = os.path.join(repacked_dec_dir, epr_spec.name + ".dec")
    if os.path.exists(epr_src):
        import shutil
        shutil.copy2(epr_src, epr_dst)
        print(f"  Copiado EPR: {epr_spec.name}.dec")

    # Paso 5: Encriptar (con caché — salta archivos sin cambios)
    print(f"\n{'=' * 60}")
    print("PASO 5/5: Encriptar archivos → ROMs de Atomiswave")
    print("=" * 60)
    os.makedirs(repacked_enc_dir, exist_ok=True)
    encrypted_count = 0
    cached_count = 0
    for spec in ROM_FILES:
        dec_path = os.path.join(repacked_dec_dir, spec.name + ".dec")
        enc_path = os.path.join(repacked_enc_dir, spec.name)
        if not os.path.exists(dec_path):
            print(f"  AVISO: {spec.name}.dec no encontrado, saltando")
            continue

        # Comparar hash del .dec actual con el que se usó para el .enc cacheado
        dec_hash = _file_hash(dec_path)
        hash_path = enc_path + ".sha256"
        cached_hash = ""
        if os.path.isfile(hash_path):
            cached_hash = open(hash_path).read().strip()

        if dec_hash == cached_hash and os.path.isfile(enc_path):
            print(f"  {spec.name}: sin cambios (caché)")
            cached_count += 1
            continue

        with open(dec_path, 'rb') as f:
            dec_data = f.read()
        enc_data = rom.encrypt_file(dec_data, spec)
        with open(enc_path, 'wb') as f:
            f.write(enc_data)
        with open(hash_path, 'w') as f:
            f.write(dec_hash)
        encrypted_count += 1

    if cached_count > 0:
        print(f"\n  {cached_count} archivo(s) sin cambios (caché), "
              f"{encrypted_count} re-encriptado(s)")

    # Crear ZIP
    print(f"\nCreando ZIP: {output_zip}")
    with zipfile.ZipFile(output_zip, 'w', zipfile.ZIP_DEFLATED) as zf:
        for spec in ROM_FILES:
            enc_path = os.path.join(repacked_enc_dir, spec.name)
            if os.path.exists(enc_path):
                zf.write(enc_path, spec.name)
                size = os.path.getsize(enc_path)
                print(f"  Añadido: {spec.name} ({size // (1024*1024)} MB)")

    zip_size = os.path.getsize(output_zip)
    elapsed = time.time() - t0
    print(f"\n{'=' * 60}")
    print(f"EMPAQUETADO COMPLETO ({elapsed:.0f}s)")
    print(f"{'=' * 60}")
    print(f"  ZIP listo: {output_zip} ({zip_size // (1024*1024)} MB)")
    print(f"\nPuedes probarlo en Flycast u otro emulador Atomiswave.")
    return True


def main():
    parser = argparse.ArgumentParser(
        description="Atomiswave Unpack/Pack - Desempacar y empacar ROMs completos",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Ejemplos:
    python3 src/unpack.py                          Desempacar KOFXI (default)
    python3 src/unpack.py unpack -g kofnw          Desempacar KOF NeoWave
    python3 src/unpack.py unpack -g ngbc            Desempacar NGBC
    python3 src/unpack.py pack -g kofnw             Empacar KOF NeoWave
    python3 src/unpack.py pack -g ngbc -o mi.zip    Empacar NGBC

Juegos soportados:
    kofxi   The King of Fighters XI          (Type 2, key=0xd3)
    kofnw   The King of Fighters NeoWave     (Type 1, key=0x99)
    ngbc    NeoGeo Battle Coliseum           (Type 2, key=0xa0)

Flujo de trabajo:
    1. python3 src/unpack.py -g GAME         Desempacar → archivos sueltos
    2. Modificar archivos en fs_extracted/
    3. python3 src/unpack.py pack -g GAME    Empacar → ZIP para emulador
""",
    )
    parser.add_argument('action', nargs='?', default='unpack',
                        choices=['unpack', 'pack'],
                        help='Acción: unpack (default) o pack')
    parser.add_argument('-g', '--game', default='kofxi',
                        choices=['kofxi', 'kofnw', 'ngbc'],
                        help='Juego: kofxi (default), kofnw, ngbc')
    parser.add_argument('-d', '--rom-dir', default='roms',
                        help='Directorio con los ROMs originales (default: ./roms)')
    parser.add_argument('-w', '--work-dir', default='.',
                        help='Directorio de trabajo (default: .)')
    parser.add_argument('-o', '--output', default=None,
                        help='Nombre del ZIP de salida')

    args = parser.parse_args()

    if args.action == 'unpack':
        success = unpack(args.rom_dir, args.work_dir, args.game)
    else:
        _, _, _, _, _, _, default_zip = _get_game_config(args.game)
        output_zip = args.output or os.path.join(args.work_dir, default_zip)
        success = pack(args.rom_dir, args.work_dir, output_zip, args.game)

    sys.exit(0 if success else 1)


if __name__ == '__main__':
    main()
