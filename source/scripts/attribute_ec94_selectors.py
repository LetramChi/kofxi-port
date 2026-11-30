#!/usr/bin/env python3
"""Attribute EC94 selectors to actions from Section 10 extras.

The dispatcher ``0C6338`` routes a selector with ``low >= 224`` through
``u32[0x8C12EC94 + u16[actor+0xEA]*4]`` and then ``[low-224]``.  A Section 10
record whose ``xflags`` has bit ``0x4000`` carries one or more 4-byte units:
``u16 x/y bits`` followed by ``u16 selector``.  The selector is the value the
engine hands to ``0x8C082408`` and later to the resource queue.

This script only *links* data.  It does not prove that the action runs, that the
unit is reached, or that a handler executes; use the forced-action and natural
recipes in the dated reports for that.  Action numbers come from Section 5 and
the ``0xA001`` animation argument in the linked Section 4 script.
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile, parse_animation_table, _LOW_NIBBLE_WIDTH  # noqa: E402
from audit_sec4_action_links import parse_sec4, parse_sec5  # noqa: E402

# EC94 handler table known from the recovered C bodies (char id -> index -> name).
# Characters outside this table may still carry selectors; they are reported
# without a handler attribution instead of being guessed or called dead.
HANDLERS = {
    0x0C: {0: "4ACE", 1: "4C32"},
    0x0E: {0: "4D9C", 1: "4D9C", 2: "4F9C", 3: "4F9C",
           4: "5238", 5: "5238", 6: "53E0", 7: "53E0"},
    0x14: {0: "5588", 1: "5588"},
    0x15: {0: "56F4"},
    0x18: {0: "5854", 1: "5854", 2: "5854"},
    0x1C: {0: "59E0", 1: "5B42"},
    0x26: {0: "5C38"},
}


def anim_to_actions(uni: UNIFile) -> dict[int, set[int]]:
    if 4 not in uni.sections or 5 not in uni.sections:
        return {}
    scripts = parse_sec4(uni.sections[4].data)
    dispatch = parse_sec5(uni.sections[5].data)
    result: dict[int, set[int]] = {}
    for row in dispatch:
        entry = row["sec4_entry"]
        if entry >= len(scripts):
            continue
        words = scripts[entry]
        for i in range(len(words) - 1):
            if words[i] == 0xA001:
                result.setdefault(words[i + 1] & 0xFFFF, set()).add(row["action_id"])
    return result


def selector_units(record) -> list[tuple[int, int]]:
    """Return (x/y bits, selector) units after the low-nibble handler payloads."""
    if not record.xflags & 0x4000:
        return []
    offset = (_LOW_NIBBLE_WIDTH[(record.xflags >> 4) & 0xF]
              + _LOW_NIBBLE_WIDTH[record.xflags & 0xF])
    extra = record.extra[offset:]
    units = []
    pos = 0
    while pos + 4 <= len(extra):
        xy, selector = struct.unpack_from("<HH", extra, pos)
        pos += 4
        units.append((xy, selector))
        if not selector & 0x2000:
            break
    return units


def scan(path: Path) -> list[dict]:
    uni = UNIFile.parse(path.read_bytes())
    if 10 not in uni.sections:
        return []
    char_id = int(path.stem.split("_")[1], 16)
    actions = anim_to_actions(uni)
    rows = []
    for anim in parse_animation_table(uni.sections[10].data):
        for frame, record in enumerate(anim.records):
            for xy, selector in selector_units(record):
                low = selector & 0xFF
                if not 224 <= low <= 255:
                    continue
                index = low - 224
                rows.append({
                    "char_id": char_id,
                    "anim": anim.anim_id,
                    "frame": frame,
                    "xy_bits": xy,
                    "selector": selector,
                    "ec94_index": index,
                    "handler": HANDLERS.get(char_id, {}).get(index),
                    "actions": sorted(actions.get(anim.anim_id, set())),
                    "file": path.name,
                })
    return rows


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", nargs="?", type=Path, default=ROOT / "fs_extracted")
    parser.add_argument("--json", type=Path)
    parser.add_argument("--character", type=lambda v: int(v, 0),
                        help="only this char id (e.g. 0x0e)")
    args = parser.parse_args()

    rows = []
    for path in sorted(args.root.glob("*.UNI")):
        rows.extend(scan(path))
    if args.character is not None:
        rows = [row for row in rows if row["char_id"] == args.character]

    if args.json:
        args.json.write_text(json.dumps(rows, indent=2) + "\n")

    print(f"{'char':>4} {'anim':>5} {'frm':>4} {'selector':>8} {'idx':>3} "
          f"{'handler':>7}  actions")
    for row in rows:
        handler = row["handler"] or "-"
        actions = ",".join(map(str, row["actions"])) or "-"
        print(f"0x{row['char_id']:02X} {row['anim']:5d} {row['frame']:4d} "
              f"{row['selector']:8d} {row['ec94_index']:3d} {handler:>7}  {actions}")
    print(f"\n{len(rows)} EC94 selector units in "
          f"{len({row['file'] for row in rows})} files")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
