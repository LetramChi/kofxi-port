#!/usr/bin/env python3
"""
KOFXI ROM Analysis Tool

Herramienta CLI para desencriptar, analizar y re-encriptar
los archivos ROM de King of Fighters XI (Atomiswave).
"""

import argparse
import os
import sys

from kofxi_tool import KofxiRom, KOFXI_ROM_FILES, KOFXI_KEY
import g1rom_fs


def cmd_info(args):
    """Muestra información del ROM: header, mpr_offset, archivos."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        print("Error: no se pudieron cargar archivos ROM")
        return 1

    print("\n=== Header Atomiswave ===")
    header = rom.get_header()
    if header:
        print(f"  Board:        {header['board_name']}")
        print(f"  Vendor:       {header['vendor_name']}")
        print(f"  Título:       {header['game_title']}")
        print(f"  Fecha:        {header['year']}-{header['month']}-{header['day']}")
        print(f"  Game PC:      0x{header['game_pc']:08X}")
        print(f"  Test PC:      0x{header['test_pc']:08X}")
        print(f"  Unkn 0/1/2:   0x{header['unkn0']:08X} 0x{header['unkn1']:08X} 0x{header['unkn2']:08X}")
        print(f"  Unkn 3:       0x{header['unkn3']:08X}")
    else:
        print("  No se pudo leer el header (falta EPR flash)")

    print(f"\n=== MPR Offset ===")
    try:
        mpr_offset = rom.get_mpr_offset()
        print(f"  MPR offset: 0x{mpr_offset:08X} ({mpr_offset} bytes)")
    except Exception as e:
        print(f"  Error leyendo mpr_offset: {e}")

    print(f"\n=== Clave de encriptación ===")
    print(f"  Key:          0x{KOFXI_KEY:02X} ({KOFXI_KEY})")
    print(f"  Permutación:  tabla {KOFXI_KEY >> 6}")
    print(f"  S-boxes:      set {(KOFXI_KEY >> 4) & 3}")
    print(f"  XOR index:    {KOFXI_KEY & 0xf}")

    return 0


def cmd_verify(args):
    """Verifica CRC32 de los archivos ROM."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        print("Error: no se pudieron cargar archivos ROM")
        return 1

    print("\n=== Verificación CRC32 ===")
    results = rom.verify_crc()
    all_ok = True
    for name, status, actual, expected in results:
        if actual is not None:
            print(f"  {name:25s}  {status:15s}  CRC: {actual:#010x}  (esperado: {expected:#010x})")
        else:
            print(f"  {name:25s}  {status}")
        if status != "OK":
            all_ok = False

    if all_ok:
        print("\n  Todos los CRC32 coinciden.")
    else:
        print("\n  Algunos archivos tienen CRC diferente o no se encontraron.")
    return 0 if all_ok else 1


def cmd_decrypt(args):
    """Desencripta los archivos ROM a un directorio de salida."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        print("Error: no se pudieron cargar archivos ROM")
        return 1

    output_dir = args.output or "decrypted"
    print(f"\nDesencriptando a: {output_dir}")
    rom.decrypt_all(output_dir)
    return 0


def cmd_encrypt(args):
    """Encripta archivos desencriptados de vuelta al formato ROM."""
    rom = KofxiRom(args.dir)
    # No necesita cargar los ROMs originales, solo necesita el crypto engine

    input_dir = args.input or "decrypted"
    output_dir = args.output or "encrypted"

    if not os.path.isdir(input_dir):
        print(f"Error: directorio de entrada no existe: {input_dir}")
        return 1

    print(f"\nEncriptando desde: {input_dir}")
    print(f"Guardando en:      {output_dir}")
    rom.encrypt_all(input_dir, output_dir)
    return 0


def cmd_dump(args):
    """Muestra un hex dump de una región del ROM."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        print("Error: no se pudieron cargar archivos ROM")
        return 1

    offset = int(args.offset, 0)
    length = int(args.length, 0) if args.length else 256
    decrypted = not args.raw

    mode = "desencriptado" if decrypted else "encriptado (raw)"
    print(f"\n=== Hex Dump ({mode}) ===")
    print(f"  Offset: 0x{offset:08X}, Longitud: {length} bytes\n")
    print(rom.dump_hex(offset, length, decrypted=decrypted))
    return 0


def cmd_mpr(args):
    """Muestra los records del filesystem MPR."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        print("Error: no se pudieron cargar archivos ROM")
        return 1

    count = args.count or 16
    print(f"\n=== Filesystem MPR ===")
    mpr_offset, records = rom.list_mpr_records(count=count)
    print(f"  MPR offset: 0x{mpr_offset:08X}\n")

    for rec in records:
        print(f"  Record {rec['index']:3d}:")
        print(f"    Nombre (raw):  {rec['name']!r}")
        print(f"    File offset:   0x{rec['file_offset']:08X}")
        print(f"    File size:     0x{rec['file_size']:08X} ({rec['file_size']} bytes)")
        # Hex dump de los primeros 32 bytes del record
        hex_str = ' '.join(f'{b:02x}' for b in rec['raw'][:32])
        print(f"    Raw (32B):     {hex_str}")
        print()
    return 0


def _load_mpr_data(args, rom):
    """Carga y concatena los datos MPR desencriptados."""
    dec_dir = args.decrypted_dir or "decrypted"
    if os.path.isdir(dec_dir):
        print(f"Cargando MPR desencriptados desde: {dec_dir}")
        return g1rom_fs.build_mpr_data_from_decrypted(dec_dir)
    else:
        print(f"No se encontró directorio de archivos desencriptados: {dec_dir}")
        print("Ejecuta primero: python src/main.py decrypt")
        return None


def cmd_fs_list(args):
    """Lista los archivos del G1ROM filesystem."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        return 1

    mpr_data = _load_mpr_data(args, rom)
    if mpr_data is None:
        return 1

    fs = g1rom_fs.parse_filesystem(mpr_data)
    files = [e for e in fs.entries if not e.is_dir]

    print(f"\n=== G1ROM Filesystem: {fs.entry_count} entradas ({len(files)} archivos) ===\n")

    # Extensiones únicas
    exts = set()
    total_size = 0
    for e in files:
        if '.' in e.name:
            exts.add(e.name.rsplit('.', 1)[1])
        total_size += e.size

    filter_ext = args.ext.lower() if args.ext else None

    for e in fs.entries:
        if e.is_dir:
            kind = "DIR "
        else:
            kind = "FILE"
        if filter_ext and not e.is_dir:
            if '.' not in e.name or e.name.rsplit('.', 1)[1].lower() != filter_ext:
                continue
        print(f"  {e.index:4d}  {kind}  {e.name:<20s}  0x{e.offset:08X}  {e.size:>10,d} bytes")

    print(f"\nTotal archivos: {len(files)}")
    print(f"Tamaño total:  {total_size:,} bytes ({total_size / (1024*1024):.1f} MB)")
    print(f"Extensiones:   {', '.join(sorted(exts))}")
    return 0


def cmd_fs_extract(args):
    """Extrae archivos del G1ROM filesystem."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        return 1

    mpr_data = _load_mpr_data(args, rom)
    if mpr_data is None:
        return 1

    fs = g1rom_fs.parse_filesystem(mpr_data)
    output_dir = args.output or "fs_extracted"

    print(f"\nExtrayendo archivos a: {output_dir}")
    count = g1rom_fs.extract_all(fs, output_dir)
    print(f"\nExtracción completada: {count} archivos")
    return 0


def cmd_fs_repack(args):
    """Reempaqueta archivos modificados al G1ROM filesystem."""
    rom = KofxiRom(args.dir)
    if not rom.load():
        return 1

    mpr_data = _load_mpr_data(args, rom)
    if mpr_data is None:
        return 1

    fs = g1rom_fs.parse_filesystem(mpr_data)
    input_dir = args.input or "fs_extracted"
    output_dir = args.output or "decrypted_modified"

    if not os.path.isdir(input_dir):
        print(f"Error: directorio de entrada no existe: {input_dir}")
        return 1

    print(f"\nReempaquetando desde: {input_dir}")
    new_mpr = g1rom_fs.repack(input_dir, fs)

    print(f"Escribiendo MPR modificados a: {output_dir}")
    g1rom_fs.write_mpr_data_to_decrypted(new_mpr, output_dir)
    print("\nReempaquetado completo.")
    print("Para re-encriptar: python src/main.py encrypt -i", output_dir)
    return 0


def cmd_test(args):
    """Ejecuta tests de verificación del motor criptográfico."""
    from aw_crypto import AWCrypto

    print("=== Test del motor criptográfico ===")
    crypto = AWCrypto(KOFXI_KEY)
    if not crypto.verify():
        print("FALLO en los tests")
        return 1

    # Verificar round-trip con un buffer pequeño
    print("Verificando round-trip de buffer...", end=" ", flush=True)
    import os as _os
    test_data = _os.urandom(1024)
    encrypted = crypto.encrypt_buffer(test_data, base_word_addr=0)
    decrypted = crypto.decrypt_buffer(encrypted, base_word_addr=0)
    if decrypted == test_data:
        print("OK")
    else:
        print("FALLO")
        return 1

    # Verificar con dirección base distinta de 0
    print("Verificando con dirección base no-cero...", end=" ", flush=True)
    encrypted2 = crypto.encrypt_buffer(test_data, base_word_addr=0x1234)
    decrypted2 = crypto.decrypt_buffer(encrypted2, base_word_addr=0x1234)
    if decrypted2 == test_data:
        print("OK")
    else:
        print("FALLO")
        return 1

    # Verificar que encriptar con diferente dirección da resultado diferente
    print("Verificando dependencia de dirección...", end=" ", flush=True)
    if encrypted != encrypted2:
        print("OK (resultados distintos para direcciones distintas)")
    else:
        print("AVISO: mismos resultados (podría ser coincidencia)")

    print("\nTodos los tests pasaron.")
    return 0


def main():
    parser = argparse.ArgumentParser(
        description="KOFXI ROM Analysis Tool - Desencriptar/analizar/re-encriptar ROMs de KOF XI (Atomiswave)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Ejemplos:
    python src/main.py info                           Ver información del ROM
    python src/main.py verify                         Verificar CRC32 de archivos
    python src/main.py decrypt                        Desencriptar todos los ROMs
    python src/main.py decrypt -o ./mi_carpeta        Desencriptar a carpeta específica
    python src/main.py encrypt -i ./decrypted -o ./   Re-encriptar archivos modificados
    python src/main.py dump 0x0 0x100                 Hex dump desencriptado
    python src/main.py dump 0x0 0x100 --raw           Hex dump sin desencriptar
    python src/main.py mpr                            Ver filesystem MPR
    python src/main.py fs-list                        Listar archivos del G1ROM filesystem
    python src/main.py fs-list --ext PAL              Filtrar por extensión
    python src/main.py fs-extract                     Extraer todos los archivos G1ROM
    python src/main.py fs-repack                      Reempaquetar archivos modificados
    python src/main.py test                           Ejecutar tests
        """,
    )
    parser.add_argument('-d', '--dir', default='roms', help='Directorio con los archivos ROM (default: ./roms)')

    subparsers = parser.add_subparsers(dest='command', help='Comando a ejecutar')

    # info
    subparsers.add_parser('info', help='Mostrar información del ROM')

    # verify
    subparsers.add_parser('verify', help='Verificar CRC32 de archivos ROM')

    # decrypt
    p_dec = subparsers.add_parser('decrypt', help='Desencriptar archivos ROM')
    p_dec.add_argument('-o', '--output', help='Directorio de salida (default: ./decrypted)')

    # encrypt
    p_enc = subparsers.add_parser('encrypt', help='Re-encriptar archivos modificados')
    p_enc.add_argument('-i', '--input', help='Directorio con archivos .dec (default: ./decrypted)')
    p_enc.add_argument('-o', '--output', help='Directorio de salida (default: ./encrypted)')

    # dump
    p_dump = subparsers.add_parser('dump', help='Hex dump de una región del ROM')
    p_dump.add_argument('offset', help='Offset en bytes (hex con 0x o decimal)')
    p_dump.add_argument('length', nargs='?', help='Longitud en bytes (default: 256)')
    p_dump.add_argument('--raw', action='store_true', help='Mostrar datos sin desencriptar')

    # mpr
    p_mpr = subparsers.add_parser('mpr', help='Mostrar filesystem MPR')
    p_mpr.add_argument('-n', '--count', type=int, help='Cantidad de records a leer (default: 16)')

    # fs-list
    p_fsl = subparsers.add_parser('fs-list', help='Listar archivos del G1ROM filesystem')
    p_fsl.add_argument('--ext', help='Filtrar por extensión (ej: PAL, UNI, ADX)')
    p_fsl.add_argument('--decrypted-dir', help='Directorio con archivos .dec')

    # fs-extract
    p_fse = subparsers.add_parser('fs-extract', help='Extraer archivos del G1ROM filesystem')
    p_fse.add_argument('-o', '--output', help='Directorio de salida (default: ./fs_extracted)')
    p_fse.add_argument('--decrypted-dir', help='Directorio con archivos .dec')

    # fs-repack
    p_fsr = subparsers.add_parser('fs-repack', help='Reempaquetar archivos al G1ROM filesystem')
    p_fsr.add_argument('-i', '--input', help='Directorio con archivos extraídos (default: ./fs_extracted)')
    p_fsr.add_argument('-o', '--output', help='Directorio de salida para .dec modificados')
    p_fsr.add_argument('--decrypted-dir', help='Directorio con archivos .dec originales')

    # test
    subparsers.add_parser('test', help='Ejecutar tests de verificación')

    args = parser.parse_args()

    if not args.command:
        parser.print_help()
        return 0

    commands = {
        'info': cmd_info,
        'verify': cmd_verify,
        'decrypt': cmd_decrypt,
        'encrypt': cmd_encrypt,
        'dump': cmd_dump,
        'mpr': cmd_mpr,
        'fs-list': cmd_fs_list,
        'fs-extract': cmd_fs_extract,
        'fs-repack': cmd_fs_repack,
        'test': cmd_test,
    }

    return commands[args.command](args)


if __name__ == '__main__':
    sys.exit(main() or 0)
