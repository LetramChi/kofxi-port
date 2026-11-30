#!/usr/bin/env python3
"""Cruza bitmaps de cobertura de PC (run_pc_coverage.py) con las funciones de kofxi.

Función = entry de Ghidra + probable_new_entries de call_targets.json; el
cuerpo va hasta el siguiente entry (incluye pools de literales, así que los
bytes son aproximados; lo que manda es si la función se tocó o no).
Une varios bitmaps: python3 analyze_pc_coverage.py a.bin b.bin [--json out.json]
"""
from __future__ import annotations

import argparse
import bisect
import json
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
KOFXI = ROOT / "docs/decomp/kofxi"
BASE = 0x8C000000
BANDS = [("plataforma 0x8C010000-0x8C05FFFF", 0x8C010000, 0x8C060000),
         ("juego 0x8C060000-0x8C0DFFFF", 0x8C060000, 0x8C0E0000),
         ("runtime 0x8C0E0000-fin", 0x8C0E0000, 0x8C108B68)]


def load_union(paths):
    data = None
    for p in paths:
        b = pathlib.Path(p).read_bytes()
        data = b if data is None else bytes(x | y for x, y in zip(data, b))
    return data


def executed(bm, addr):
    off = addr - BASE
    return bool(bm[off >> 4] >> ((off >> 1) & 7) & 1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("bitmaps", nargs="+")
    ap.add_argument("--json", type=pathlib.Path)
    a = ap.parse_args()
    bm = load_union(a.bitmaps)

    sym = json.loads((KOFXI / "ghidra_symbols.json").read_text())
    ct = json.loads((KOFXI / "call_targets.json").read_text())
    entries = {int(f["addr"], 16): f["name"] for f in sym["functions"]}
    for k in ct["probable_new_entries"]:
        entries.setdefault(int(k, 16), "probable_" + k)
    lo, hi = (int(x, 16) for x in ct["code_range"])
    addrs = sorted(x for x in entries if lo <= x < hi)
    verified = set()
    for line in (KOFXI / "progress.md").read_text().splitlines():
        c = [x.strip() for x in line.split("|")]
        if len(c) > 5 and c[1].startswith("0x"):
            verified.add(int(c[1], 16))

    funcs = []
    for i, s in enumerate(addrs):
        e = addrs[i + 1] if i + 1 < len(addrs) else hi
        n_ins = sum(executed(bm, x) for x in range(s, e, 2))
        funcs.append({"addr": s, "name": entries[s], "size": e - s,
                      "exec_slots": n_ins})
    hit = [f for f in funcs if f["exec_slots"]]
    tot_b = sum(f["size"] for f in funcs)
    hit_b = sum(f["size"] for f in hit)
    print(f"funciones tocadas: {len(hit)}/{len(funcs)} ({100*len(hit)/len(funcs):.1f} %)")
    print(f"bytes de cuerpo de las tocadas: {hit_b/1024:.0f} KiB de {tot_b/1024:.0f} KiB "
          f"({100*hit_b/tot_b:.1f} %)")
    exec_b = sum(f["exec_slots"] for f in funcs) * 2
    print(f"bytes de instrucciones realmente ejecutadas: {exec_b/1024:.1f} KiB")
    print("\npor banda:")
    for name, b0, b1 in BANDS:
        fs = [f for f in funcs if b0 <= f["addr"] < b1]
        h = [f for f in fs if f["exec_slots"]]
        print(f"  {name}: {len(h)}/{len(fs)} funciones, "
              f"{sum(f['size'] for f in h)/1024:.0f}/{sum(f['size'] for f in fs)/1024:.0f} KiB")
    vh = [f for f in funcs if f["addr"] in verified]
    print(f"\nlevantadas (verified) y tocadas: "
          f"{sum(1 for f in vh if f['exec_slots'])}/{len(vh)}")
    if a.json:
        a.json.write_text(json.dumps(
            [{**f, "addr": hex(f["addr"])} for f in funcs if f["exec_slots"]], indent=1))


if __name__ == "__main__":
    main()
