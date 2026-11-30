#!/usr/bin/env python3
"""Verify observed extra lengths against the recovered xflags handler widths.

This checks block boundaries only.  It deliberately does not assign gameplay
meaning to the consumed bytes or alter the canonical Section 10 parser.
"""
from __future__ import annotations

import argparse
import json
from collections import Counter, defaultdict
from pathlib import Path

HANDLER_WIDTH = (0, 0, 2, 2, 4, 2, 4, 2,
                 2, 2, 4, 6, 0, 0, 2, 4)


def predicted_width(xflags: int) -> int | None:
    # Both high bits select independent four-byte units.  0x4000 is consumed
    # before 0x8000 by the Section 10 reader.
    width = sum(HANDLER_WIDTH[(xflags >> shift) & 0xF]
                for shift in (0, 4, 8))
    width += sum(4 for flag in (0x4000, 0x8000) if xflags & flag)
    return width


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("inventory", type=Path)
    ap.add_argument("--flags", nargs="+", type=lambda s: int(s, 0),
                    default=[0x0020, 0x0034, 0x0077, 0x8011,
                             0x8030, 0x8034, 0x8064])
    args = ap.parse_args()
    rows = json.loads(args.inventory.read_text(encoding="utf-8"))
    for flag in args.flags:
        lengths = Counter(r["extra_len"] for r in rows if r["xflags"] == flag)
        if not lengths:
            continue
        expected = predicted_width(flag)
        matching = sum(n for length, n in lengths.items() if length == expected)
        tails = Counter(
            r.get("unclassified_tail_len", max(0, r["extra_len"] - expected))
            for r in rows if r["xflags"] == flag and expected is not None)
        print(f"0x{flag:04X}: predicted={expected if expected is not None else 'unknown'} "
              f"observed={dict(sorted(lengths.items()))} "
              f"matching={matching}/{sum(lengths.values())} "
              f"tails={dict(sorted(tails.items())) if expected is not None else 'unknown'}")


if __name__ == "__main__":
    main()
