#!/usr/bin/env python3
"""Survey undecoded Section 10 payloads across the extracted roster.

This intentionally uses the canonical parser for the outer frame records and
then tests candidate grammars inside ``AnimFrameRecord.extra``.  It is meant
to distinguish genuine hitbox geometry from parser desynchronisation and from
secondary sprite/effect records embedded after a frame.
"""
from __future__ import annotations

import argparse
import hashlib
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def looks_like_effect_record(data: bytes, offset: int) -> bool:
    """Candidate 20-byte secondary record seen inside xflags=0x77 payloads.

    Unlike normal animation records, flags2 commonly has bit 0x4000 and the
    sprite/frame reference at +16 is not restricted to Section 11's 0..1023
    descriptor range.
    """
    if offset + 20 > len(data):
        return False
    flags2 = u16(data, offset + 4)
    return (flags2 & 7) == 7 and (flags2 & 0x30) == 0


def effect_chain_length(extra: bytes) -> tuple[int, int] | None:
    """Detect the old ``extra`` mis-segmentation shape.

    After the 12-bit frame-reference fix this should largely disappear:
    those 24-byte units are main 20-byte records plus xflags=0x0077's
    confirmed 4-byte payload, not secondary records.
    """
    for prefix in (0, 4):
        remaining = len(extra) - prefix
        if remaining < 24 or remaining % 24:
            continue
        count = remaining // 24
        if all(looks_like_effect_record(extra, prefix + i * 24)
               for i in range(count)):
            return prefix, count
    return None


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("root", nargs="?", type=Path,
                        default=ROOT / "fs_extracted")
    parser.add_argument("--large", type=int, default=64,
                        help="minimum half-width or half-height to list")
    parser.add_argument("--details", action="store_true",
                        help="print every large-box occurrence")
    parser.add_argument("--top", type=int, default=30,
                        help="number of xflags rows and box signatures to show")
    args = parser.parse_args()

    files = sorted(args.root.glob("*.UNI"))
    xflags = Counter()
    lengths: dict[int, Counter[int]] = defaultdict(Counter)
    chains: dict[int, Counter[tuple[int, int]]] = defaultdict(Counter)
    large_boxes = []
    animation_hashes: dict[int, Counter[str]] = defaultdict(Counter)
    total_records = 0

    for path in files:
        uni = UNIFile.parse(path.read_bytes())
        sec10 = uni.sections.get(10)
        if sec10 is None:
            continue
        for anim in parse_animation_table(sec10.data):
            raw = sec10.data[anim.offset:anim.offset + anim.size]
            animation_hashes[anim.anim_id][hashlib.sha256(raw).hexdigest()[:12]] += 1
            for seq, record in enumerate(anim.records):
                total_records += 1
                xflags[record.xflags] += 1
                lengths[record.xflags][len(record.extra)] += 1
                chain = effect_chain_length(record.extra)
                if chain:
                    chains[record.xflags][chain] += 1
                for box in record.hitboxes:
                    if (box.collision_half_w >= args.large or
                            box.collision_half_h >= args.large):
                        large_boxes.append((
                            path.name, anim.anim_id, seq, record.xflags,
                            record.hitbox_mask, box.slot, box.box_id,
                            box.x_center, box.y_center,
                            box.collision_half_w, box.collision_half_h,
                            len(record.extra), chain,
                        ))

    print(f"files={len(files)} records={total_records} xflags={len(xflags)}")
    print("\nxflags and extra lengths:")
    for flag, count in xflags.most_common(args.top):
        lens = ", ".join(f"{n}:{c}" for n, c in lengths[flag].most_common())
        parsed = sum(chains[flag].values())
        print(f"  0x{flag:04X} records={count:6d} chains={parsed:5d} "
              f"lengths=[{lens}]")
        if chains[flag]:
            detail = ", ".join(
                f"prefix={p}/records={n}:{c}"
                for (p, n), c in chains[flag].most_common())
            print(f"             chain_shapes=[{detail}]")

    signatures = Counter(row[1:11] for row in large_boxes)
    print(f"\nlarge boxes (threshold={args.large}): {len(large_boxes)} "
          f"occurrences, {len(signatures)} signatures")
    print("count anim seq xf mask slot id x y half_w half_h")
    for signature, count in signatures.most_common(args.top):
        anim, seq, xf, mask, slot, box_id, x, y, hw, hh = signature
        print(f"{count:5d} {anim:4d} {seq:3d} 0x{xf:04X} 0x{mask:02X} "
              f"{slot} 0x{box_id:02X} {x:4d} {y:3d} {hw:3d} {hh:3d}")

    print("\nselected cross-file animation identity:")
    for anim_id in (586, 711):
        hashes = animation_hashes.get(anim_id, Counter())
        detail = ", ".join(f"{digest}:{count}" for digest, count in hashes.most_common())
        print(f"  anim {anim_id}: files={sum(hashes.values())} "
              f"unique_payloads={len(hashes)} [{detail}]")

    if not args.details:
        return
    print("\nfile anim seq xf mask slot id x y half_w half_h extra chain")
    for row in large_boxes:
        path, anim, seq, xf, mask, slot, box_id, x, y, hw, hh, size, chain = row
        print(f"{path} {anim:4d} {seq:3d} 0x{xf:04X} 0x{mask:02X} "
              f"{slot} 0x{box_id:02X} {x:4d} {y:3d} {hw:3d} {hh:3d} "
              f"{size:3d} {chain or '-'}")


if __name__ == "__main__":
    main()
