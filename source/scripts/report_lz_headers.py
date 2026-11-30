#!/usr/bin/env python3
"""Inventory the on-disk wrappers found in extracted KOF XI .lz files.

This deliberately does not decode the stream.  The old decoder's output is
not an independent oracle, so this report only records bytes that are directly
observable in the ROM image: capacity word and signatures/offsets.
"""
from collections import Counter, defaultdict
from pathlib import Path
import argparse
import struct


def classify(data: bytes) -> str:
    if data.find(b"GBIX") == 5 and data.find(b"PVRT") == 18:
        return "PVR-wrapper (GBIX@5, PVRT@18)"
    if data.find(b"GBIX") == 5:
        return "GBIX@5 (PVRT absent/other)"
    if data.find(b"maz") == 5:
        return "MAZ-wrapper (maz@5)"
    if len(data) >= 8 and data[4:8] == b"\x04\x07\x00\x00":
        return "ST_GP-like table (0x0407 at +4)"
    return "other/raw"


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path)
    args = ap.parse_args()
    counts = Counter()
    examples = defaultdict(list)
    for path in sorted(args.root.glob("*.lz")):
        data = path.read_bytes()
        declared = struct.unpack_from("<I", data, 0)[0] if len(data) >= 4 else 0
        kind = classify(data)
        counts[kind] += 1
        if len(examples[kind]) < 6:
            examples[kind].append(f"{path.name} ({len(data)} B, cap=0x{declared:x})")
    print(f"files={sum(counts.values())}")
    for kind, count in counts.most_common():
        print(f"{count:3d}  {kind}")
        for item in examples[kind]:
            print(f"      {item}")


if __name__ == "__main__":
    main()
