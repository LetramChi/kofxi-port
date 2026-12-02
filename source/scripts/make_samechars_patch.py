#!/usr/bin/env python3
"""Genera una fmem1 Atomiswave con SAME CHARS (PS SAME) activo de forma permanente,
sin depender del flag de debug en RAM ni de un cheat del host.

Rutina 0x8C06779C(ctx, id, flag) (ver docs/research/runtime/unlock-bosses-2026-11-10.md):
tras resolver si el personaje esta desbloqueado, comprueba el bit 0x80 de
0x8C35AB40 (PS SAME) en 0x8C0678E2/E4:

    8C0678E2: tst #128,r0      ; r0 = *0x8C35AB40
    8C0678E4: bf   0x8c06792e  ; si el bit esta activo, salta el bucle de "ya elegido"

Si el bit NO esta activo, sigue a un bucle (0x8c0678f8..0x8c067926) que recorre los
3 miembros del propio lado y devuelve "bloqueado" (1) si el id ya esta en el equipo.

Patch: cambiar el `bf` (branch-if-false, condicional) por un `bra` (branch siempre)
al mismo destino. Mismo opcode de 16 bits, mismo desplazamiento (0x23), solo cambia
el byte alto (0x8B -> 0xA0). Con esto el bucle de "ya elegido" nunca se ejecuta y se
puede repetir personaje en el equipo sin tocar el flag de debug ni RAM en runtime.

fmem1+0x579E5 (0x8C0678E5 en RAM): 8B -> A0.

Parte de la fmem1 descifrada ORIGINAL (no de roms/, que puede llevar otros parches) y
exige que los dos bytes en 0x579E4 valgan 23 8B (bf #0x23). Escribe
<out>/dec/ax3201p01.fmem1.dec y <out>/rom/ax3201p01.fmem1.

  python3 scripts/make_samechars_patch.py [--dec decrypted/ax3201p01.fmem1.dec] --out DIR
"""
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'src'))
from aw_crypto import AWCrypto  # noqa: E402

OFFSET = 0x579E4
KEY = 0xD3


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--dec', type=Path, default=ROOT / 'decrypted/ax3201p01.fmem1.dec')
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    data = bytearray(args.dec.read_bytes())
    if data[OFFSET] != 0x23 or data[OFFSET + 1] != 0x8B:
        sys.exit('fmem1 inesperada: en 0x%X se esperaba 23 8B (bf #0x23), hay %02X %02X'
                 % (OFFSET, data[OFFSET], data[OFFSET + 1]))
    data[OFFSET + 1] = 0xA0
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
