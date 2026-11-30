#!/usr/bin/env python3
"""Correlate Section 10 extras with canonical hitboxes in the same record.

This is deliberately descriptive: co-occurrence is not proof that an extra
creates a box, and absence of a canonical box is not proof that it does not.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+", type=Path)
    ap.add_argument("--flags", nargs="+", type=lambda s: int(s, 0),
                    default=[0x0034, 0x8000, 0x8030, 0x8034, 0x8064,
                             0xC000, 0xC011])
    args = ap.parse_args()

    print("# Static extra/canonical-hitbox correlation")
    for path in args.files:
        uni = UNIFile.parse(path.read_bytes())
        counts = {flag: [0, 0, 0] for flag in args.flags}
        examples = {flag: [] for flag in args.flags}
        for anim in parse_animation_table(uni.sections[10].data):
            for seq, record in enumerate(anim.records):
                if not record.extra or record.xflags not in counts:
                    continue
                counts[record.xflags][0] += 1
                attack = [h for h in record.hitboxes if h.box_id >= 0x20]
                if attack:
                    counts[record.xflags][1] += 1
                    if len(examples[record.xflags]) < 8:
                        examples[record.xflags].append(
                            (anim.anim_id, seq, record.frame_id,
                             [(h.slot, h.box_id) for h in attack]))
                else:
                    counts[record.xflags][2] += 1
        print(f"\n## {path.name}")
        for flag in args.flags:
            total, with_attack, without_attack = counts[flag]
            if not total:
                continue
            print(f"0x{flag:04X}: records={total} "
                  f"same_record_attack={with_attack} "
                  f"no_same_record_attack={without_attack}")
            for example in examples[flag]:
                print(f"  example anim={example[0]} seq={example[1]} "
                      f"fid={example[2]} boxes={example[3]}")


if __name__ == "__main__":
    main()
