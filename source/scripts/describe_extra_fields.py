#!/usr/bin/env python3
"""Describe byte/word variation inside complete Section 10 extra spans."""
from __future__ import annotations

import argparse
import json
import struct
from collections import Counter
from pathlib import Path


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("inventory", type=Path)
    ap.add_argument("--flags", nargs="+", type=lambda s: int(s, 0),
                    default=[0x0034, 0x8034, 0x8064])
    ap.add_argument("--top", type=int, default=5)
    args = ap.parse_args()
    rows = json.loads(args.inventory.read_text(encoding="utf-8"))
    for flag in args.flags:
        payloads = [bytes.fromhex(r["extra_hex"]) for r in rows
                    if r["xflags"] == flag]
        if not payloads:
            continue
        print(f"0x{flag:04X}: records={len(payloads)}")
        for offset in range(max(map(len, payloads))):
            values = Counter(p[offset] for p in payloads if offset < len(p))
            if not values:
                continue
            common = ", ".join(f"{value:02x}:{count}"
                               for value, count in values.most_common(args.top))
            print(f"  byte[{offset:02d}] n={sum(values.values()):5d} "
                  f"unique={len(values):3d} range={min(values):02x}..{max(values):02x} "
                  f"top={common}")
        if all(len(p) >= 2 for p in payloads):
            words = [struct.unpack_from("<H", p, offset)[0]
                     for p in payloads for offset in range(0, len(p) - 1, 2)]
            print(f"  little-endian words: unique={len(set(words))} "
                  f"range=0x{min(words):04x}..0x{max(words):04x}")


if __name__ == "__main__":
    main()
