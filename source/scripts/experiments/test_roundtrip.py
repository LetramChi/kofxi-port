#!/usr/bin/env python3
"""Quick round-trip test with the actual EPR ROM file."""
from kofxi_tool import KofxiRom, KOFXI_ROM_FILES
import zlib, time

rom = KofxiRom('.')
rom.load()

spec = KOFXI_ROM_FILES[0]  # fmem1 (8 MB)
print(f'\nTest round-trip con {spec.name}...')

t0 = time.time()
decrypted = rom.decrypt_file(spec)
t1 = time.time()
print(f'  Decrypt: {t1-t0:.1f}s')

encrypted = rom.encrypt_file(decrypted, spec)
t2 = time.time()
print(f'  Encrypt: {t2-t1:.1f}s')

original = rom.file_data[spec.name]
if encrypted == original:
    print('  Round-trip: PERFECTO - datos identicos al original')
else:
    print('  Round-trip: FALLO - datos diferentes')
    for i in range(len(original)):
        if encrypted[i] != original[i]:
            print(f'  Primera diferencia en byte {i:#x}')
            break

crc = zlib.crc32(encrypted) & 0xFFFFFFFF
status = "OK" if crc == spec.crc32 else "FALLO"
print(f'  CRC32: {crc:#010x} (esperado: {spec.crc32:#010x}) {status}')
