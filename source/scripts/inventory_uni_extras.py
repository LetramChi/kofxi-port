#!/usr/bin/env python3
"""Inventory Section 10 payloads across character UNI files.

This is intentionally descriptive: it does not claim that every byte after
an animation record is a hitbox. It reports xflags, sizes and representative
payloads so candidate subformats can be correlated against runtime.
"""
from __future__ import annotations

import collections
import glob
import argparse
import json
import hashlib
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


HANDLER_WIDTH = (0, 0, 2, 2, 4, 2, 4, 2,
                 2, 2, 4, 6, 0, 0, 2, 4)


def handler_len(xflags: int) -> int:
    """Bytes explained by the recovered runtime handler table.

    The two high bits select independent four-byte units.  The Section 10
    reader consumes 0x4000 before 0x8000, after the three low-nibble units.
    """
    width = sum(HANDLER_WIDTH[(xflags >> shift) & 0xF]
                for shift in (0, 4, 8))
    return width + sum(4 for flag in (0x4000, 0x8000) if xflags & flag)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", metavar="PATH", help="guardar inventario normalizado")
    args = ap.parse_args()
    global_flags = collections.Counter()
    global_lengths = collections.Counter()
    examples: dict[int, tuple[str, int, int, int, str]] = {}
    normalized: list[dict] = []
    totals = [0, 0, 0, 0]
    for path in sorted(glob.glob("fs_extracted/*.UNI")):
        uni = UNIFile.parse(open(path, "rb").read())
        if 10 not in uni.sections:
            print(f"{os.path.basename(path):18} (sin Section 10; omitido)")
            continue
        anims = parse_animation_table(uni.sections[10].data)
        records = [r for a in anims for r in a.records]
        extras = [r for r in records if r.extra]
        totals[0] += len(anims)
        totals[1] += len(records)
        totals[2] += len(extras)
        totals[3] += sum(len(r.extra) for r in extras)
        for a in anims:
            for seq, r in enumerate(a.records):
                if not r.extra:
                    continue
                consumed = handler_len(r.xflags)
                tail = r.extra[consumed:] if len(r.extra) > consumed else b""
                global_flags[r.xflags] += 1
                global_lengths[len(r.extra)] += 1
                normalized.append({
                    "file": os.path.basename(path), "anim_id": a.anim_id,
                    "seq": seq, "frame_id": r.frame_id,
                    "file_offset": uni.sections[10].offset + r.offset,
                    "extra_offset": uni.sections[10].offset + r.offset + 20 +
                        6 * r.hitbox_mask.bit_count(),
                    "extra_len": len(r.extra), "xflags": r.xflags,
                    "handler_len": consumed,
                    "unclassified_tail_len": len(tail),
                    "unclassified_tail_hex": tail.hex(" "),
                    "hitbox_mask": r.hitbox_mask,
                    "hitbox_active": r.hitbox_active,
                    "sha256": hashlib.sha256(r.extra).hexdigest(),
                    "extra_hex": r.extra.hex(" "),
                })
                examples.setdefault(r.xflags, (
                    os.path.basename(path), a.anim_id, r.frame_id,
                    len(r.extra), r.extra[:16].hex(" ")))
        print(f"{os.path.basename(path):18} anims={len(anims):4} records={len(records):5} "
              f"extras={len(extras):5} bytes={sum(len(r.extra) for r in extras):6}")

    print(f"TOTAL anims={totals[0]} records={totals[1]} extras={totals[2]} bytes={totals[3]}")
    print("\nTOP xflags:")
    for flag, count in global_flags.most_common(35):
        print(f"  0x{flag:04x}: {count:6}  sample={examples[flag]}")
    print("\nTOP payload lengths:")
    print("  " + ", ".join(f"{n}B:{count}" for n, count in global_lengths.most_common(30)))
    if args.json:
        with open(args.json, "w", encoding="utf-8") as out:
            json.dump(normalized, out, ensure_ascii=False, separators=(",", ":"))
        print(f"\nWrote {len(normalized)} normalized records to {args.json}")


if __name__ == "__main__":
    main()
