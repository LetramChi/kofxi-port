#!/usr/bin/env python3
"""Schaltet das bilineare Texturfiltern in KOF XI Atomiswave ab (Point Sampling).

Uebernimmt die drei NOPs des Dreamcast-Ports (siehe
docs/research/runtime/bilinear-dc-port-2026-11-13.md auf main). Jede Stelle ist ein
`or`, das die TSP-FilterMode-Bits (13-14) setzt; mit `nop` bleibt FilterMode 0.

  fmem1+0x000622 (0x8C010522): 4b 20 or r4,r0  globaler TSP-Setter fn_8c010516
  fmem1+0x0A9184 (0x8C0B9084): 1b 20 or r1,r0  fn_8c0b8f4e, Bit 0x2000 von ctx+0x494
  fmem1+0x0A9208 (0x8C0B9108): 2b 21 or r2,r1  fn_8c0b8f4e, Bit 0x4000 von ctx+0x494

fmem1-Offset = Payload-Offset + 0x100 = Guest-Adresse - 0x8C00FF00.

Eingabe ist ein VERSCHLUESSELTES fmem1 (z.B. der v10-Kombi-Build), damit der Patch auf
beliebige bestehende Varianten gestapelt werden kann. Es wird entschluesselt, die
Original-Bytes werden geprueft, gepatcht, einmal verschluesselt und der Rundlauf
verifiziert. Die Eingabe wird nie veraendert.

  py -3 scripts/make_bilinear_off_patch.py --in ROM --out DIR
"""
import argparse
import hashlib
import io
import sys
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'src'))

KEY = 0xD3
LOAD_BASE = 0x8C00FF00
NOP = b'\x09\x00'
SITES = (
    (0x000622, b'\x4b\x20', 'or r4,r0 (fn_8c010516, globaler TSP-Setter)'),
    (0x0A9184, b'\x1b\x20', 'or r1,r0 (fn_8c0b8f4e, Bit 0x2000)'),
    (0x0A9208, b'\x2b\x21', 'or r2,r1 (fn_8c0b8f4e, Bit 0x4000)'),
)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--in', dest='src', type=Path, required=True,
                    help='verschluesseltes ax3201p01.fmem1')
    ap.add_argument('--out', type=Path, required=True, help='Ausgabeordner')
    args = ap.parse_args()

    from aw_crypto import AWCrypto
    with redirect_stdout(io.StringIO()):  # Init-Meldung enthaelt Nicht-ASCII
        crypto = AWCrypto(KEY)

    enc_in = args.src.read_bytes()
    dec = bytearray(crypto.decrypt_buffer(enc_in))

    for off, orig, what in SITES:
        got = bytes(dec[off:off + 2])
        if got != orig:
            sys.exit('FEHLER: fmem1+0x%06X erwartet %s, gefunden %s (%s)'
                     % (off, orig.hex(' '), got.hex(' '), what))
    for off, orig, what in SITES:
        dec[off:off + 2] = NOP
        print('fmem1+0x%06X (0x%08X): %s -> 09 00  %s'
              % (off, LOAD_BASE + off, orig.hex(' '), what))

    enc_out = bytes(crypto.encrypt_buffer(bytes(dec)))
    if bytes(crypto.decrypt_buffer(enc_out)) != bytes(dec):
        sys.exit('FEHLER: Rundlauf encrypt/decrypt stimmt nicht')
    changed = sum(1 for a, b in zip(enc_in, enc_out) if a != b)
    if len(enc_out) != len(enc_in) or changed != 6:
        sys.exit('FEHLER: unerwartete Aenderung im Chiffrat (%d Bytes)' % changed)

    rom = args.out / 'rom' / 'ax3201p01.fmem1'
    decf = args.out / 'dec' / 'ax3201p01.fmem1.dec'
    for p, data in ((rom, enc_out), (decf, bytes(dec))):
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
        print('%s  sha256=%s' % (p, hashlib.sha256(data).hexdigest()))


if __name__ == '__main__':
    main()
