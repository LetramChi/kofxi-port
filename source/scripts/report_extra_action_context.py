#!/usr/bin/env python3
"""List action IDs that reach Section 10 records in selected extra families."""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "webapp"))

from pal_uni_parser import UNIFile  # noqa: E402
from pal_uni_parser import parse_animation_table  # noqa: E402


def parse_sec5_dispatch(data: bytes) -> list[tuple[int, int, int]]:
    out = []
    for action in range((len(data) - 0x16) // 4):
        off = 0x16 + action * 4
        out.append((struct.unpack_from("<H", data, off)[0],
                    data[off + 2], data[off + 3]))
    return out


def parse_sec4_animids(data: bytes) -> list[list[int]]:
    count = struct.unpack_from("<H", data, 0)[0]
    base = 2 + count * 2
    offsets = [base + struct.unpack_from("<H", data, 2 + i * 2)[0]
               for i in range(count)]
    result = []
    for i, start in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < count else len(data)
        ids = []
        for pos in range(start, min(end, len(data) - 3), 2):
            if struct.unpack_from("<H", data, pos)[0] == 0xA001:
                ids.append(struct.unpack_from("<H", data, pos + 2)[0])
        result.append(ids)
    return result


def parse_sec19_categories(data: bytes, count: int) -> list[list[int]]:
    """Sección 19: categorías crudas por actionID."""
    if len(data) < 0x14:
        return [[] for _ in range(count)]
    base = struct.unpack_from("<H", data, 0)[0]
    result = []
    for action in range(count):
        p = base + 2 + action * 2
        if p + 2 > len(data):
            result.append([])
            continue
        p = base + struct.unpack_from("<H", data, p)[0]
        categories = []
        while p < len(data) and len(categories) < 8 and data[p] != 0xFF:
            categories.append(data[p])
            p += 1
        result.append(categories)
    return result


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("uni", type=Path)
    ap.add_argument("--flags", nargs="+", type=lambda s: int(s, 0),
                    default=[0x0034, 0x8000, 0x8034, 0x8064, 0xC000, 0xC011])
    ap.add_argument("--actions", nargs="+", type=int,
                    help="inspeccionar estas acciones aunque no tengan extra")
    args = ap.parse_args()

    uni = UNIFile.parse(args.uni.read_bytes())
    dispatch = parse_sec5_dispatch(uni.sections[5].data)
    entry_anims = parse_sec4_animids(uni.sections[4].data)
    categories = parse_sec19_categories(uni.sections[19].data, len(dispatch))
    anims = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
    selected_actions = set(args.actions or ())
    for action, (entry, typ, slot) in enumerate(dispatch):
        if selected_actions and action not in selected_actions:
            continue
        anim_ids = entry_anims[entry] if entry < len(entry_anims) else []
        for anim_id in anim_ids:
            anim = anims.get(anim_id)
            if anim is None:
                continue
            for seq, record in enumerate(anim.records):
                selected = (record.extra and record.xflags in args.flags)
                if selected_actions:
                    selected = True
                if selected:
                    boxes = ""
                    if selected_actions and record.hitboxes:
                        boxes = " boxes=" + ",".join(
                            f"s{hb.slot}:id=0x{hb.box_id:02x}/"
                            f"hw={hb.half_width}/hh={hb.half_height}"
                            for hb in record.hitboxes)
                    print(f"action={action:3d} entry={entry:3d} type={typ} "
                          f"slot={slot} anim={anim_id:3d} seq={seq:2d} "
                          f"frame_id={record.frame_id:4d} "
                          f"sec19={categories[action]} "
                          f"xflags=0x{record.xflags:04X} len={len(record.extra):3d} "
                          f"extra={record.extra[:24].hex(' ')}{boxes}")


if __name__ == "__main__":
    main()
