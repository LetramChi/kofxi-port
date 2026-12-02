#!/usr/bin/env python3
"""Print filesystem-relative ranges for every extracted .lz asset.

The output is intended to configure runtime watchpoints: MPR_FILE offsets are
word-based, while the manifest offsets and sizes are byte-based.
"""
from pathlib import Path
import argparse


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("extracted", type=Path, help="directory containing _manifest.txt")
    args = ap.parse_args()
    rows = []
    for line in (args.extracted / "_manifest.txt").read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        idx, name, off, size, fname = line.split("\t")
        if fname.lower().endswith(".lz"):
            start = int(off, 0)
            length = int(size, 0)
            rows.append((start, int(idx), name, length, fname))
    for start, idx, name, length, fname in sorted(rows):
        # MPR_FILE uses halfword units relative to the first-file record.
        print(f"{idx:4d} {name:24s} byte=0x{start:08x}..0x{start+length:08x} "
              f"words=0x{start//2:08x}..0x{(start+length+1)//2:08x} size={length}")
    print(f"total_lz={len(rows)}")


if __name__ == "__main__":
    main()
