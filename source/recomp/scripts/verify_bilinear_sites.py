#!/usr/bin/env python3
"""Verifica los tres sitios del parche "bilinear off" del port de Dreamcast.

El TXT del GDI parchea ``track04.iso`` en 0x522, 0xa9084 y 0xa9108. Ese archivo
es el ``1ST_READ.BIN`` del port, que a su vez es el ``fmem1`` de Atomiswave con
la cabecera de 0x100 bytes eliminada. El recomp carga el mismo payload en
0x8C010000, mientras que el port lo carga en 0x8C010100: por eso las
direcciones guest del TXT **no** son las del recomp (restar 0x100).

Uso:
    python3 recomp/scripts/verify_bilinear_sites.py
    python3 recomp/scripts/verify_bilinear_sites.py "King of Fighters XI GDI/track04.iso"
    python3 recomp/scripts/verify_bilinear_sites.py --write-out /tmp/kofxi_nobilinear.bin

El script solo lee el archivo de entrada. Con ``--write-out`` escribe una copia
con los tres ``nop``; nunca modifica el original ni el GDI.
"""
from __future__ import annotations

import argparse
import hashlib
import shutil
from pathlib import Path

# (offset dentro de 1ST_READ.BIN / payload, bytes originales, qué instrucción es)
SITES = (
    (0x000522, b"\x4b\x20", "or r4,r0  (fn_8c010516, TSP FilterMode global)"),
    (0x00A9084, b"\x1b\x20", "or r1,r0  (fn_8c0b8f4e, bit 0x2000 de ctx+0x494)"),
    (0x00A9108, b"\x2b\x21", "or r2,r1  (fn_8c0b8f4e, bit 0x4000 de ctx+0x494)"),
)
NOP = b"\x09\x00"
PAYLOAD_GUEST_BASE = 0x8C010000   # recomp: payload[0] = 0x8C010000
DREAMCAST_GUEST_BASE = 0x8C010100  # port: track04[0] = 0x8C010100


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def classify(data: bytes, offset: int, original: bytes) -> str:
    got = data[offset:offset + 2]
    if got == original:
        return "original"
    if got == NOP:
        return "parcheado (nop)"
    return f"desconocido ({got.hex()})"


def main() -> int:
    root = Path(__file__).resolve().parents[2]
    default = root / "recomp/games/kofxi/extracted/kofxi_payload.bin"
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("file", nargs="?", default=str(default),
                    help="1ST_READ.BIN/track04.iso o kofxi_payload.bin (por defecto el payload)")
    ap.add_argument("--write-out", metavar="PATH",
                    help="escribe una copia con los tres nop (no toca la entrada)")
    ap.add_argument("--restore", metavar="PATH",
                    help="escribe una copia con los tres bytes originales (A/B del port)")
    args = ap.parse_args()

    path = Path(args.file)
    if not path.is_file():
        ap.error(f"no existe: {path}")
    data = path.read_bytes()
    print(f"archivo: {path}")
    print(f"tamaño:  {len(data)} bytes  sha256={sha256(data)}")
    print()

    states = []
    for offset, original, what in SITES:
        state = classify(data, offset, original)
        states.append(state)
        print(f"offset 0x{offset:06X}  {what}")
        print(f"  bytes: {data[offset:offset + 2].hex(' '):8s}  {state}")
        print(f"  recomp guest: 0x{PAYLOAD_GUEST_BASE + offset:08X}"
              f"   (usar este en el recomp)")
        print(f"  port DC guest: 0x{DREAMCAST_GUEST_BASE + offset:08X}"
              f"   (NO usar en el recomp: +0x100)")
    print()

    original_count = states.count("original")
    patched_count = sum(1 for s in states if s.startswith("parcheado"))
    if original_count == 3:
        print("Resultado: los tres sitios están ORIGINALES. Es el binario sin el parche.")
    elif patched_count == 3:
        print("Resultado: los tres sitios están PARCHEADOS con nop. Es el build del port")
        print("de Dreamcast con el filtrado desactivado (y ya incluye otros cambios del port).")
    else:
        print("Resultado: estado MIXTO; no es ni el original ni el build parcheado completo.")

    if args.write_out:
        if original_count != 3:
            print("No se escribe la copia: solo se parchea un binario con los tres sitios originales.")
            return 1
        out = Path(args.write_out)
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, out)
        with out.open("r+b") as f:
            for offset, _original, _what in SITES:
                f.seek(offset)
                f.write(NOP)
        print(f"Escrito: {out} ({len(data)} bytes, sha256={sha256(out.read_bytes())})")
        print("Para el experimento guest-code, apunta [binary] path a esta copia y regenera el")
        print("código del recomp; no escribas las direcciones guest del TXT en el recomp.")

    if args.restore:
        if patched_count != 3:
            print("No se restaura: solo se restauran los tres sitios si están los tres parcheados.")
            return 1
        out = Path(args.restore)
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, out)
        with out.open("r+b") as f:
            for offset, original, _what in SITES:
                f.seek(offset)
                f.write(original)
        print(f"Restaurado: {out} ({len(data)} bytes, sha256={sha256(out.read_bytes())})")
        print("Es una copia para comparar el port con el filtrado original; el GDI no se toca.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
