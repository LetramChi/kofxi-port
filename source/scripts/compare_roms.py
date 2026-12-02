#!/usr/bin/env python3
"""
compare_roms.py — Comparación exhaustiva de ROMs originales vs reempaquetados

Compara en 4 niveles:
  1. Archivos encriptados originales vs reempaquetados (CRC32, tamaño, diff)
  2. Archivos desencriptados originales vs reempaquetados
  3. Buffer MPR completo original vs reempaquetado
  4. Archivos del filesystem extractados vs round-trip

Uso:
  python3 compare_roms.py              Comparación completa
  python3 compare_roms.py --quick      Solo CRC32 y tamaños
  python3 compare_roms.py --repack     Ejecutar pack primero, luego comparar
"""

import argparse
import os
import sys
import zlib
import struct

BASE_DIR = os.path.dirname(os.path.abspath(__file__))


# ─── Utilidades ───────────────────────────────────────────────────

def crc32(data: bytes) -> int:
    return zlib.crc32(data) & 0xFFFFFFFF


def file_crc32(path: str) -> int:
    with open(path, 'rb') as f:
        return crc32(f.read())


def find_first_diff(a: bytes, b: bytes) -> tuple:
    """Retorna (offset, byte_a, byte_b) de la primera diferencia, o None."""
    min_len = min(len(a), len(b))
    for i in range(min_len):
        if a[i] != b[i]:
            return (i, a[i], b[i])
    if len(a) != len(b):
        return (min_len, None, None)
    return None


def count_diffs(a: bytes, b: bytes) -> int:
    """Cuenta bytes diferentes entre dos buffers."""
    min_len = min(len(a), len(b))
    diffs = sum(1 for i in range(min_len) if a[i] != b[i])
    diffs += abs(len(a) - len(b))
    return diffs


def diff_regions(a: bytes, b: bytes, context: int = 0) -> list:
    """Encuentra regiones contiguas de diferencias."""
    min_len = min(len(a), len(b))
    regions = []
    in_diff = False
    start = 0
    for i in range(min_len):
        if a[i] != b[i]:
            if not in_diff:
                start = i
                in_diff = True
        else:
            if in_diff:
                regions.append((start, i))
                in_diff = False
    if in_diff:
        regions.append((start, min_len))
    return regions


def hex_preview(data: bytes, offset: int, length: int = 16) -> str:
    """Muestra un preview hex de datos en un offset."""
    chunk = data[offset:offset + length]
    return ' '.join(f'{b:02X}' for b in chunk)


# ─── Nivel 1: Archivos encriptados ───────────────────────────────

def compare_encrypted(rom_dir, repacked_enc_dir, expected_crcs):
    print("\n" + "=" * 70)
    print("NIVEL 1: Comparación de archivos ENCRIPTADOS (originales vs repacked)")
    print("=" * 70)

    results = []
    all_match = True

    for name, expected_crc in expected_crcs:
        orig_path = os.path.join(rom_dir, name)
        repack_path = os.path.join(repacked_enc_dir, name)

        orig_exists = os.path.exists(orig_path)
        repack_exists = os.path.exists(repack_path)

        if not orig_exists:
            print(f"  {name}: ORIGINAL NO ENCONTRADO")
            results.append((name, "ORIG_MISSING", None, None, expected_crc))
            all_match = False
            continue
        if not repack_exists:
            print(f"  {name}: REEMPAQUETADO NO ENCONTRADO")
            results.append((name, "REPACK_MISSING", None, None, expected_crc))
            all_match = False
            continue

        orig_size = os.path.getsize(orig_path)
        repack_size = os.path.getsize(repack_path)

        orig_crc = file_crc32(orig_path)
        repack_crc = file_crc32(repack_path)

        size_match = orig_size == repack_size
        crc_match = orig_crc == repack_crc
        expected_match = orig_crc == expected_crc

        status = "OK" if crc_match else "DIFERENTE"
        if not size_match:
            status = f"TAMAÑO DIFF ({orig_size} vs {repack_size})"

        print(f"  {name}:")
        print(f"    Original : size={orig_size:>10,}  CRC32=0x{orig_crc:08X}  {'(expected OK)' if expected_match else f'(expected 0x{expected_crc:08X} MISMATCH!)'}")
        print(f"    Repacked : size={repack_size:>10,}  CRC32=0x{repack_crc:08X}  [{status}]")

        if not crc_match:
            all_match = False
            # Cargar ambos y buscar primera diferencia
            with open(orig_path, 'rb') as f:
                orig_data = f.read()
            with open(repack_path, 'rb') as f:
                repack_data = f.read()
            diff = find_first_diff(orig_data, repack_data)
            if diff and diff[1] is not None:
                offset, a, b = diff
                total_diffs = count_diffs(orig_data, repack_data)
                regions = diff_regions(orig_data, repack_data)
                print(f"    Primera diff: offset 0x{offset:08X} (orig=0x{a:02X}, repack=0x{b:02X})")
                print(f"    Total bytes diferentes: {total_diffs:,} ({total_diffs * 100 / max(len(orig_data), 1):.2f}%)")
                print(f"    Regiones diferentes: {len(regions)}")
                if len(regions) <= 10:
                    for start, end in regions:
                        print(f"      0x{start:08X} - 0x{end:08X} ({end - start:,} bytes)")
                else:
                    for start, end in regions[:5]:
                        print(f"      0x{start:08X} - 0x{end:08X} ({end - start:,} bytes)")
                    print(f"      ... y {len(regions) - 5} regiones más")

        results.append((name, status, orig_crc, repack_crc, expected_crc))

    print(f"\n  Resultado nivel 1: {'TODOS IDÉNTICOS ✓' if all_match else 'HAY DIFERENCIAS ✗'}")
    return all_match, results


# ─── Nivel 2: Archivos desencriptados ────────────────────────────

def compare_decrypted(dec_dir, repacked_dec_dir):
    print("\n" + "=" * 70)
    print("NIVEL 2: Comparación de archivos DESENCRIPTADOS (.dec)")
    print("=" * 70)

    dec_files = sorted([f for f in os.listdir(dec_dir) if f.endswith('.dec')])
    all_match = True
    results = []

    for fname in dec_files:
        orig_path = os.path.join(dec_dir, fname)
        repack_path = os.path.join(repacked_dec_dir, fname)

        if not os.path.exists(repack_path):
            print(f"  {fname}: NO ENCONTRADO en repacked_dec/")
            all_match = False
            results.append((fname, "MISSING"))
            continue

        orig_size = os.path.getsize(orig_path)
        repack_size = os.path.getsize(repack_path)

        orig_crc = file_crc32(orig_path)
        repack_crc = file_crc32(repack_path)

        if orig_crc == repack_crc:
            print(f"  {fname}: IDÉNTICO (CRC=0x{orig_crc:08X}, {orig_size:,} bytes)")
            results.append((fname, "OK"))
        else:
            all_match = False
            with open(orig_path, 'rb') as f:
                orig_data = f.read()
            with open(repack_path, 'rb') as f:
                repack_data = f.read()

            diff = find_first_diff(orig_data, repack_data)
            total_diffs = count_diffs(orig_data, repack_data)
            regions = diff_regions(orig_data, repack_data)

            print(f"  {fname}: DIFERENTE")
            print(f"    Tamaños: orig={orig_size:,} repack={repack_size:,}")
            print(f"    CRC32: orig=0x{orig_crc:08X} repack=0x{repack_crc:08X}")
            if diff and diff[1] is not None:
                print(f"    Primera diff: offset 0x{diff[0]:08X}")
                print(f"    Original  @ 0x{diff[0]:08X}: {hex_preview(orig_data, diff[0])}")
                print(f"    Repacked  @ 0x{diff[0]:08X}: {hex_preview(repack_data, diff[0])}")
            print(f"    Total bytes diferentes: {total_diffs:,} ({total_diffs * 100 / max(len(orig_data), 1):.2f}%)")
            print(f"    Regiones diferentes: {len(regions)}")
            if len(regions) <= 10:
                for start, end in regions:
                    print(f"      0x{start:08X} - 0x{end:08X} ({end - start:,} bytes)")
            results.append((fname, "DIFF", total_diffs, len(regions)))

    print(f"\n  Resultado nivel 2: {'TODOS IDÉNTICOS ✓' if all_match else 'HAY DIFERENCIAS ✗'}")
    return all_match, results


# ─── Nivel 3: Buffer MPR completo ────────────────────────────────

def compare_mpr_buffers(dec_dir, repacked_dec_dir):
    print("\n" + "=" * 70)
    print("NIVEL 3: Comparación de buffer MPR completo (secuencial)")
    print("=" * 70)

    sys.path.insert(0, BASE_DIR)
    import g1rom_fs

    print("  Construyendo buffer MPR original...")
    orig_mpr = g1rom_fs.build_mpr_data_from_decrypted(dec_dir, verbose=False)
    print(f"    Tamaño: {len(orig_mpr):,} bytes ({len(orig_mpr) // (1024*1024)} MB)")

    print("  Construyendo buffer MPR reempaquetado...")
    repack_mpr = g1rom_fs.build_mpr_data_from_decrypted(repacked_dec_dir, verbose=False)
    print(f"    Tamaño: {len(repack_mpr):,} bytes ({len(repack_mpr) // (1024*1024)} MB)")

    if orig_mpr == repack_mpr:
        print("\n  Buffers MPR: IDÉNTICOS ✓")
        return True, orig_mpr, repack_mpr

    diff = find_first_diff(orig_mpr, repack_mpr)
    total_diffs = count_diffs(orig_mpr, repack_mpr)
    regions = diff_regions(orig_mpr, repack_mpr)

    print(f"\n  Buffers MPR: DIFERENTES ✗")
    if diff and diff[1] is not None:
        print(f"    Primera diff: offset 0x{diff[0]:08X}")
        print(f"    Original  : {hex_preview(orig_mpr, diff[0], 32)}")
        print(f"    Repacked  : {hex_preview(repack_mpr, diff[0], 32)}")

        # Identificar en qué MROM cae
        mrom_idx = diff[0] // 0x2000000
        mrom_names = ["mrom1", "mrom2", "mrom3", "mrom4", "mrom5", "mrom6", "mrom7"]
        if mrom_idx < len(mrom_names):
            local_off = diff[0] % 0x2000000
            print(f"    → Dentro de {mrom_names[mrom_idx]} offset local 0x{local_off:08X}")

    print(f"    Total bytes diferentes: {total_diffs:,} ({total_diffs * 100 / max(len(orig_mpr), 1):.2f}%)")
    print(f"    Regiones diferentes: {len(regions)}")

    # Intentar correlacionar con entradas del filesystem
    try:
        fs = g1rom_fs.parse_filesystem(orig_mpr, verbose=False)
        # Verificar si las diferencias están en el área de filesystem table
        fs_table_end = fs.entry_count * 64
        table_diffs = sum(1 for s, e in regions if s < fs_table_end)
        data_diffs = sum(1 for s, e in regions if s >= fs_table_end)
        print(f"    Diferencias en tabla FS (0-0x{fs_table_end:X}): {table_diffs} regiones")
        print(f"    Diferencias en datos de archivos: {data_diffs} regiones")
    except Exception:
        pass

    return False, orig_mpr, repack_mpr


# ─── Nivel 4: Archivos del filesystem ────────────────────────────

def compare_filesystem_files(dec_dir, repacked_dec_dir, fs_dir):
    print("\n" + "=" * 70)
    print("NIVEL 4: Comparación archivo-por-archivo del filesystem")
    print("=" * 70)

    sys.path.insert(0, BASE_DIR)
    import g1rom_fs

    # Extraer desde buffer original
    print("  Parseando filesystem original...")
    orig_mpr = g1rom_fs.build_mpr_data_from_decrypted(dec_dir, verbose=False)
    orig_fs = g1rom_fs.parse_filesystem(orig_mpr, verbose=False)

    # Extraer desde buffer reempaquetado
    print("  Parseando filesystem reempaquetado...")
    repack_mpr = g1rom_fs.build_mpr_data_from_decrypted(repacked_dec_dir, verbose=False)
    repack_fs = g1rom_fs.parse_filesystem(repack_mpr, verbose=False)

    print(f"  Original: {orig_fs.entry_count} entradas, Repacked: {repack_fs.entry_count} entradas")

    if orig_fs.entry_count != repack_fs.entry_count:
        print(f"  ✗ Entry count diferente!")
        return False

    # Comparar cada entrada
    match = 0
    mismatch = 0
    offset_diff = 0
    size_diff = 0
    data_diff = 0

    for orig_e, repack_e in zip(orig_fs.entries, repack_fs.entries):
        if orig_e.is_dir:
            continue
        if orig_e.name != repack_e.name:
            print(f"  ✗ Nombre diff en index {orig_e.index}: '{orig_e.name}' vs '{repack_e.name}'")
            mismatch += 1
            continue

        if orig_e.offset != repack_e.offset:
            offset_diff += 1
        if orig_e.size != repack_e.size:
            size_diff += 1

        # Comparar datos reales
        if orig_e.size > 0 and repack_e.size > 0:
            orig_data = orig_mpr[orig_e.offset:orig_e.offset + orig_e.size]
            repack_data = repack_mpr[repack_e.offset:repack_e.offset + repack_e.size]
            if orig_data == repack_data:
                match += 1
            else:
                data_diff += 1
                mismatch += 1
                if data_diff <= 5:
                    print(f"  ✗ Datos diferentes: {orig_e.name} "
                          f"(orig@0x{orig_e.offset:08X}:{orig_e.size}, "
                          f"repack@0x{repack_e.offset:08X}:{repack_e.size})")
        elif orig_e.size == 0 and repack_e.size == 0:
            match += 1
        else:
            mismatch += 1

    total = match + mismatch
    print(f"\n  Archivos con datos idénticos: {match}/{total}")
    if offset_diff > 0:
        print(f"  Archivos con offset diferente: {offset_diff} (normal si hubo reubicación)")
    if size_diff > 0:
        print(f"  Archivos con tamaño diferente: {size_diff}")
    if data_diff > 0:
        print(f"  Archivos con datos diferentes: {data_diff}")

    all_match = mismatch == 0
    print(f"\n  Resultado nivel 4: {'TODOS IDÉNTICOS ✓' if all_match else 'HAY DIFERENCIAS ✗'}")
    return all_match


# ─── Nivel 5: Crypto round-trip rápido ───────────────────────────

def test_crypto_roundtrip():
    print("\n" + "=" * 70)
    print("NIVEL 5: Test de round-trip criptográfico (encrypt ∘ decrypt = id)")
    print("=" * 70)

    sys.path.insert(0, BASE_DIR)
    from aw_crypto import AWCrypto
    from kofxi_tool import KOFXI_KEY, KOFXI_ROM_FILES

    crypto = AWCrypto(KOFXI_KEY)

    # Test con cada archivo ROM
    all_ok = True
    for spec in KOFXI_ROM_FILES:
        orig_path = os.path.join(BASE_DIR, spec.name)
        if not os.path.exists(orig_path):
            continue

        with open(orig_path, 'rb') as f:
            orig_enc = f.read()

        base_word_addr = spec.offset // 2

        # Solo testear los primeros 64 KB para rapidez
        test_size = min(len(orig_enc), 65536)
        sample = orig_enc[:test_size]

        dec = crypto.decrypt_buffer(sample, base_word_addr)
        re_enc = crypto.encrypt_buffer(dec, base_word_addr)

        if re_enc == sample:
            print(f"  {spec.name}: encrypt(decrypt(data)) == data ✓ (probado {test_size:,} bytes)")
        else:
            print(f"  {spec.name}: encrypt(decrypt(data)) ≠ data ✗")
            diff = find_first_diff(sample, re_enc)
            if diff:
                print(f"    Primera diff a offset 0x{diff[0]:08X}")
            all_ok = False

    print(f"\n  Resultado nivel 5: {'CRYPTO SIMÉTRICO ✓' if all_ok else 'CRYPTO ASIMÉTRICO ✗'}")
    return all_ok


# ─── Main ────────────────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(description="Comparación exhaustiva de ROMs")
    parser.add_argument('--quick', action='store_true', help='Solo CRC32 y tamaños')
    parser.add_argument('--repack', action='store_true', help='Ejecutar pack primero')
    parser.add_argument('--rom-dir', default=BASE_DIR, help='Directorio con ROMs originales')
    args = parser.parse_args()

    rom_dir = args.rom_dir
    dec_dir = os.path.join(BASE_DIR, "decrypted")
    repacked_dec_dir = os.path.join(BASE_DIR, "repacked_dec")
    repacked_enc_dir = os.path.join(BASE_DIR, "repacked_enc")
    fs_dir = os.path.join(BASE_DIR, "fs_extracted")

    if args.repack:
        print("Ejecutando pack primero...")
        import unpack
        unpack.pack(rom_dir, BASE_DIR, os.path.join(BASE_DIR, "_compare_test.zip"))
        print()

    # CRC32 esperados de MAME
    sys.path.insert(0, BASE_DIR)
    from kofxi_tool import KOFXI_ROM_FILES
    expected_crcs = [(spec.name, spec.crc32) for spec in KOFXI_ROM_FILES]

    print("╔══════════════════════════════════════════════════════════════════════╗")
    print("║          COMPARACIÓN EXHAUSTIVA: ORIGINALES vs REEMPAQUETADOS       ║")
    print("╚══════════════════════════════════════════════════════════════════════╝")

    # Verificaciones previas
    if not os.path.isdir(repacked_enc_dir):
        print(f"\nERROR: No existe {repacked_enc_dir}")
        print("Ejecuta primero: python3 unpack.py pack")
        print("O usa: python3 compare_roms.py --repack")
        return 1

    # Nivel 1: Encriptados
    enc_ok, enc_results = compare_encrypted(rom_dir, repacked_enc_dir, expected_crcs)

    if args.quick:
        print("\n" + "=" * 70)
        print("RESUMEN (modo rápido)")
        print("=" * 70)
        print(f"  Encriptados: {'✓' if enc_ok else '✗'}")
        return 0 if enc_ok else 1

    # Nivel 2: Desencriptados
    dec_ok = True
    if os.path.isdir(repacked_dec_dir):
        dec_ok, dec_results = compare_decrypted(dec_dir, repacked_dec_dir)

    # Nivel 3: Buffer MPR
    mpr_ok = True
    if os.path.isdir(repacked_dec_dir):
        mpr_ok, orig_mpr, repack_mpr = compare_mpr_buffers(dec_dir, repacked_dec_dir)

    # Nivel 4: Archivos del filesystem
    fs_ok = True
    if os.path.isdir(repacked_dec_dir):
        fs_ok = compare_filesystem_files(dec_dir, repacked_dec_dir, fs_dir)

    # Nivel 5: Crypto round-trip
    crypto_ok = test_crypto_roundtrip()

    # Resumen final
    print("\n" + "=" * 70)
    print("RESUMEN FINAL")
    print("=" * 70)
    print(f"  Nivel 1 — Archivos encriptados:    {'IDÉNTICOS ✓' if enc_ok else 'DIFERENTES ✗'}")
    print(f"  Nivel 2 — Archivos desencriptados:  {'IDÉNTICOS ✓' if dec_ok else 'DIFERENTES ✗'}")
    print(f"  Nivel 3 — Buffer MPR completo:      {'IDÉNTICO ✓' if mpr_ok else 'DIFERENTE ✗'}")
    print(f"  Nivel 4 — Archivos del filesystem:  {'IDÉNTICOS ✓' if fs_ok else 'DIFERENTES ✗'}")
    print(f"  Nivel 5 — Crypto round-trip:        {'SIMÉTRICO ✓' if crypto_ok else 'ASIMÉTRICO ✗'}")

    all_ok = enc_ok and dec_ok and mpr_ok and fs_ok and crypto_ok
    if all_ok:
        print("\n  ══► RESULTADO GLOBAL: TODO OK — Los ROMs reempaquetados son idénticos ✓")
    else:
        print("\n  ══► RESULTADO GLOBAL: HAY DIFERENCIAS ✗")
        if not enc_ok:
            print("      → Los archivos encriptados finales difieren de los originales")
        if not dec_ok:
            print("      → Los archivos desencriptados intermedios difieren")
        if not mpr_ok:
            print("      → El buffer MPR reconstruido difiere del original")
        if not fs_ok:
            print("      → Algunos archivos del filesystem tienen datos diferentes")
        if not crypto_ok:
            print("      → El sistema de encriptación no es simétrico (bug crítico)")

    return 0 if all_ok else 1


if __name__ == '__main__':
    sys.exit(main())
