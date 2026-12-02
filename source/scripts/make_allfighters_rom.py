#!/usr/bin/env python3
"""Genera la fmem1 Atomiswave con el desbloqueo "All Fighters" a nivel de ROM.

Es el unico byte que separa gdrom_KOFXI_v5 de gdrom_KOFXI_v5_AllFighters (Darksoft):
fmem1+0x5675A (0x8C06665A), el inmediato de `mov #0,r2` en la rutina 0x8C066646 que arma la
mascara de liberacion 0x8C18F09A. 00 -> FF deja activos los 5 bits de time release y los de
Shion/Magaki sin depender del save. Ver docs/research/runtime/unlock-bosses-2026-11-10.md.

Parte de la fmem1 descifrada ORIGINAL (no de roms/, que lleva otros parches) y exige que el
byte valga 00. Escribe <out>/dec/ax3201p01.fmem1.dec y <out>/rom/ax3201p01.fmem1.

  python3 scripts/make_allfighters_rom.py [--dec decrypted/ax3201p01.fmem1.dec] --out DIR
"""
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'src'))
from aw_crypto import AWCrypto  # noqa: E402

OFFSET = 0x5675A
KEY = 0xD3


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--dec', type=Path, default=ROOT / 'decrypted/ax3201p01.fmem1.dec')
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    data = bytearray(args.dec.read_bytes())
    if data[OFFSET] != 0x00 or data[OFFSET + 1] != 0xE2:
        sys.exit('fmem1 inesperada: en 0x%X se esperaba E2 00 (mov #0,r2), hay %02X %02X'
                 % (OFFSET, data[OFFSET + 1], data[OFFSET]))
    data[OFFSET] = 0xFF
    (args.out / 'dec').mkdir(parents=True, exist_ok=True)
    (args.out / 'rom').mkdir(parents=True, exist_ok=True)
    (args.out / 'dec/ax3201p01.fmem1.dec').write_bytes(data)
    crypto = AWCrypto(KEY)
    enc = bytes(crypto.encrypt_buffer(bytes(data)))
    (args.out / 'rom/ax3201p01.fmem1').write_bytes(enc)
    back = bytes(crypto.decrypt_buffer(enc))
    if back != bytes(data):
        sys.exit('la ida y vuelta de cifrado no reproduce la fmem1')
    orig = args.dec.read_bytes()
    diff = [i for i in range(len(orig)) if orig[i] != data[i]]
    print('bytes cambiados:', [hex(i) for i in diff], 'ida y vuelta OK')


if __name__ == '__main__':
    main()
