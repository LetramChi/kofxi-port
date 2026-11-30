#!/usr/bin/env python3
"""Summarize bytes left after the recovered Section 10 handler payload.

The tail is intentionally not decoded.  It may contain nested records or
data for another consumer; this report only measures repetition and gives
stable examples for follow-up runtime probes.
"""
from __future__ import annotations

import argparse
import collections
import json
from pathlib import Path

from inventory_uni_extras import handler_len


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("inventory", type=Path)
    ap.add_argument("--flags", nargs="+", type=lambda s: int(s, 0),
                    help="limita el informe a estos xflags")
    ap.add_argument("--min-tail", type=int, default=1)
    ap.add_argument("--top", type=int, default=8)
    args = ap.parse_args()

    rows = json.loads(args.inventory.read_text(encoding="utf-8"))
    selected = set(args.flags) if args.flags else None
    by_flag: dict[int, list[tuple[dict, bytes]]] = collections.defaultdict(list)
    for row in rows:
        if selected is not None and row["xflags"] not in selected:
            continue
        payload = bytes.fromhex(row["extra_hex"])
        consumed = handler_len(row["xflags"])
        tail = payload[consumed:]
        if len(tail) >= args.min_tail:
            by_flag[row["xflags"]].append((row, tail))

    print("# Colas posteriores al payload explicado por handlers")
    print()
    print("> Inventario descriptivo; no implica semántica del consumidor.")
    print()
    print("| xflags | registros con cola | longitudes | colas exactas más repetidas |")
    print("|---:|---:|---|---|")
    for flag, group in sorted(by_flag.items(), key=lambda item: (-len(item[1]), item[0])):
        lengths = collections.Counter(len(tail) for _, tail in group)
        lengths_text = ", ".join(f"{n}B ({c})" for n, c in lengths.most_common(5))
        common = collections.Counter(tail.hex(" ") for _, tail in group)
        common_text = "; ".join(f"`{raw}` ×{count}"
                                for raw, count in common.most_common(args.top))
        print(f"| `0x{flag:04X}` | {len(group):,} | {lengths_text} | {common_text} |")

    print()
    print("## Ejemplos de colas largas")
    print()
    print("| archivo | anim | seq | xflags | handler | tail |")
    print("|---|---:|---:|---:|---:|---|")
    examples = []
    for group in by_flag.values():
        for row, tail in group:
            examples.append((len(tail), row, tail))
    for _length, row, tail in sorted(
            examples, key=lambda item: (-item[0], item[1]["file"], item[1]["anim_id"]))[:args.top]:
        print(f"| {row['file']} | {row['anim_id']} | {row['seq']} | "
              f"`0x{row['xflags']:04X}` | {handler_len(row['xflags'])} | "
              f"`{tail.hex(' ')}` |")


if __name__ == "__main__":
    main()
