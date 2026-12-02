#!/usr/bin/env python3
"""Describe el nibble 5 de los extras de Sec10 con la semántica del guest.

El handler `0x8C083B9C` (nibble 5) escribe el u16 del cursor multiplicado
por 16 en el canal de dos ejes del actor: `+32` para el eje 1 y `+36` para
el eje 2 (`shll2` dos veces).  El nibble 2 (`0x8C0839E8`) escribe el mismo
valor **crudo** en `+40`/`+44`.

El nibble 3 (`0x8C083A70`) escribe un 16.8 fijo en `+40`/`+44`, y el nibble 6
(`0x8C083C20`) escribe dos u16 (el primero `<<8`, el segundo `<<1`) en el
mismo grupo de campos.
"""
from __future__ import annotations

import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402

NIBBLE_WIDTH = (0, 0, 2, 2, 4, 2, 4, 2, 2, 2, 4, 6, 0, 0, 2, 4)


def iter_records(uni):
    for anim in parse_animation_table(uni.sections[10].data):
        for rec in anim.records:
            yield anim, rec


def nibbles_of(xflags: int) -> tuple[int, int]:
    """Los dos nibbles bajos que el motor despacha, en su orden."""
    return ((xflags >> 4) & 0xF, xflags & 0xF)


def main() -> int:
    root = ROOT / "fs_extracted"
    counts = Counter()
    valores = defaultdict(list)
    files = sorted(root.glob("*.UNI"))
    for path in files:
        try:
            uni = UNIFile.parse(path.read_bytes())
        except Exception:
            continue
        for anim, rec in iter_records(uni):
            if not rec.extra:
                continue
            hi, lo = nibbles_of(rec.xflags)
            # el motor avanza el cursor: primero el nibble alto, luego el bajo
            off = 0
            for nib in (hi, lo):
                if nib == 5:
                    if off + 2 <= len(rec.extra):
                        raw = struct.unpack_from("<H", rec.extra, off)[0]
                        counts[path.name] += 1
                        valores[path.name].append((raw, rec.xflags))
                off += NIBBLE_WIDTH[nib]
    total = sum(counts.values())
    print(f"registros con nibble 5: {total} en {len(counts)} personajes")
    print()
    print("personaje                         registros  valores (u16 crudo)       x16")
    for name, n in counts.most_common():
        vals = sorted({v[0] for v in valores[name]})
        par = [v for v in vals if v % 16 == 0]
        print(f"  {name:20s} {n:8d}  {vals[:8]}{'...' if len(vals) > 8 else ''}"
              f"   {len(par)}/{len(vals)} multiplos de 16")
    todos = sorted({v[0] for vs in valores.values() for v in vs})
    print()
    print(f"valores distintos del nibble 5 en todo el corpus: {len(todos)}")
    print("  ", todos[:40])
    print("  todos multiplos de 16:", all(v % 16 == 0 for v in todos))
    print("  todos negativos (signo):", all(v > 0x7FFF for v in todos))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
