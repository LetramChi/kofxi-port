#!/usr/bin/env python3
"""Cuenta instrucciones SH-4 `jsr @Rn` por bandas, sin requerir Ghidra.

La partición usa entries de Ghidra y asigna cada instrucción hasta la entry
siguiente. Los pools de literales dentro de ese intervalo pueden producir
falsos positivos; el resultado es un conteo de candidatos, no de callbacks.
"""

import argparse
import json
import struct
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
IMAGE_BASE = 0x8C00FF00
GAME = (0x8C060000, 0x8C0E0000)
PLATFORM = (0x8C010000, 0x8C060000)
LOAD_WINDOW = 40


def count(image: bytes, functions: list[dict]) -> dict:
    entries = sorted(int(f["addr"], 16) for f in functions)
    ends = dict(zip(entries, entries[1:] + [IMAGE_BASE + len(image)]))
    counts = {"game": Counter(), "platform": Counter(), "other": Counter()}
    sites = {k: [] for k in counts}
    for start in entries:
        end = ends[start]
        group = ("game" if GAME[0] <= start < GAME[1] else
                 "platform" if PLATFORM[0] <= start < PLATFORM[1] else "other")
        last_load = {}
        for pc in range(start, min(end, IMAGE_BASE + len(image) - 1), 2):
            off = pc - IMAGE_BASE
            word = struct.unpack_from(">H", image, off)[0]
            if word >> 12 == 0xD:  # mov.l @(disp,PC),Rn
                disp = word & 0xFF
                literal = ((pc + 4) & ~3) + disp * 4
                loff = literal - IMAGE_BASE
                if 0 <= loff <= len(image) - 4:
                    target = struct.unpack_from(">I", image, loff)[0]
                    last_load[(word >> 8) & 15] = (pc, target)
            elif word & 0xF0FF == 0x400B:  # jsr @Rn
                reg = (word >> 8) & 15
                load = last_load.get(reg)
                resolved = load is not None and pc - load[0] <= LOAD_WINDOW
                counts[group]["total"] += 1
                counts[group]["literal_loaded_recently" if resolved else "unresolved"] += 1
                sites[group].append({"pc": f"0x{pc:08X}", "function": f"0x{start:08X}",
                                     "register": f"r{reg}", "target": f"0x{load[1]:08X}" if resolved else None})
    return {"counts": {k: dict(v) for k, v in counts.items()}, "sites": sites}


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--image", type=Path, default=ROOT / "decrypted/ax3201p01.fmem1.dec")
    ap.add_argument("--symbols", type=Path, default=ROOT / "docs/decomp/kofxi/ghidra_symbols.json")
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()
    image = args.image.read_bytes()
    symbols = json.loads(args.symbols.read_text())
    result = count(image, symbols["functions"])
    if args.out:
        args.out.write_text(json.dumps(result, indent=2) + "\n")
    for band, counts in result["counts"].items():
        print(f"{band:8} {counts.get('total', 0):4} jsr @Rn; "
              f"{counts.get('literal_loaded_recently', 0):4} con literal reciente; "
              f"{counts.get('unresolved', 0):4} sin resolver")


if __name__ == "__main__":
    main()
