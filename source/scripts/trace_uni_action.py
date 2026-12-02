#!/usr/bin/env python3
"""Traza la cadena accion -> animacion -> sprite de un .UNI.

Cadena (ver ``docs/research/runtime/uni-animation-reference-chain-2026-11-12.md``):

    comando (entrada) -> tabla de comandos (Sec1) -> actionID
    actionID -> Sec5 dispatch -> (entry Sec4, type, slot)
    entry Sec4 -> lista de animIDs (opcode 0xA001)
    animID -> Sec10 animacion -> registros/frames
    frame_id -> descriptor Sec11 (TD) -> tile_refs
    tile_ref -> Sec22 (32 bytes por tile 8x8 4bpp)

Uso:
    python3 scripts/trace_uni_action.py fs_extracted/0032_000E.UNI --action 209
    python3 scripts/trace_uni_action.py fs_extracted/0074_0023.UNI --action 206 --all-actions
"""

from __future__ import annotations

import argparse
import struct
from pathlib import Path

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def u16(data: bytes, off: int) -> int:
    return struct.unpack_from("<H", data, off)[0]


def u32(data: bytes, off: int) -> int:
    return struct.unpack_from("<I", data, off)[0]


def sec5_dispatch(data: bytes) -> list[tuple[int, int, int]]:
    count = (len(data) - 0x16) // 4
    return [(u16(data, 0x16 + a * 4), data[0x16 + a * 4 + 2],
             data[0x16 + a * 4 + 3]) for a in range(count)]


def sec4_entries(data: bytes) -> list[tuple[int, int, list[int]]]:
    count = u16(data, 0)
    base = 2 + count * 2
    offsets = [base + u16(data, 2 + i * 2) for i in range(count)]
    out = []
    for i, start in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < len(offsets) else len(data)
        ids: list[int] = []
        pos = start
        while pos + 4 <= min(end, len(data)):
            if u16(data, pos) == 0xA001:
                ids.append(u16(data, pos + 2))
                pos += 4
            else:
                pos += 2
        out.append((start, end, ids))
    return out


def td_offsets(uni: UNIFile) -> list[int]:
    if 11 not in uni.sections:
        return []
    section = uni.sections[11]
    count = u32(section.data, 0)
    return [section.offset + u32(section.data, 4 + i * 4) for i in range(count)]


def trace(uni: UNIFile, action: int) -> list[str]:
    out: list[str] = []
    s4 = uni.sections.get(4)
    s5 = uni.sections.get(5)
    s10 = uni.sections.get(10)
    if not s4 or not s5 or not s10:
        return [f"accion {action}: faltan Sec4/Sec5/Sec10"]
    dispatch = sec5_dispatch(s5.data)
    entries = sec4_entries(s4.data)
    anims = {a.anim_id: a for a in parse_animation_table(s10.data)}
    tds = td_offsets(uni)
    s22 = uni.sections.get(22)
    if action >= len(dispatch):
        return [f"accion {action}: fuera del dispatch Sec5 ({len(dispatch)})"]
    entry, typ, slot = dispatch[action]
    out.append(f"accion {action}: Sec5 +{0x16 + action * 4:#x} -> entry {entry} "
               f"(type {typ} slot {slot})")
    if entry >= len(entries):
        out.append(f"  entry {entry}: fuera de Sec4 ({len(entries)})")
        return out
    start, end, ids = entries[entry]
    out.append(f"  Sec4 +{start:#x}..{end:#x} (entry {entry}) -> anims {ids}")
    for anim_id in ids:
        anim = anims.get(anim_id)
        if anim is None:
            out.append(f"    anim {anim_id}: FALTA en Sec10")
            continue
        out.append(f"    anim {anim_id}: Sec10 +{anim.offset:#x} size {anim.size} "
                   f"frames {len(anim.records)}")
        for record in anim.records[:3]:
            out.append(f"      frame dur {record.duration} frame_id {record.frame_id} "
                       f"hitbox_mask {record.hitbox_mask:#x} xflags {record.xflags:#x}")
            if record.frame_id < len(tds):
                off = tds[record.frame_id]
                td = uni.tile_descriptors[record.frame_id]
                refs = list(td.tile_refs)
                out.append(f"        TD {record.frame_id}: Sec11 +{off:#x} "
                           f"{td.width_units}x{td.height_units} units "
                           f"tile_refs {len(refs)}")
                if refs and s22:
                    head = ", ".join(str(r) for r in refs[:8])
                    out.append(f"        Sec22 refs[{len(refs)}]: {head}"
                               f"{' ...' if len(refs) > 8 else ''} "
                               f"(cada tile 32 B, base +{s22.offset:#x})")
            else:
                out.append(f"        TD {record.frame_id}: FALTA en Sec11")
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("uni", type=Path)
    ap.add_argument("--action", type=int, action="append",
                    help="actionID a trazar (repetible)")
    ap.add_argument("--all-actions", action="store_true",
                    help="traza todas las acciones de la tabla de comandos (Sec1)")
    args = ap.parse_args()

    data = args.uni.read_bytes()
    uni = UNIFile.parse(data)
    actions = list(args.action or [])
    if args.all_actions:
        if 1 not in uni.sections:
            ap.error("el UNI no tiene Sec1 (tabla de comandos)")
        sec1 = uni.sections[1].data
        count = u16(sec1, u16(sec1, 8))
        for i in range(count):
            actions.append(u16(sec1, u16(sec1, 8) + 2 + i * 22))
    if not actions:
        ap.error("indica --action o --all-actions")

    print(f"{args.uni}: Sec4 +{uni.sections[4].offset:#x} Sec5 +{uni.sections[5].offset:#x} "
          f"Sec10 +{uni.sections[10].offset:#x} Sec11 +{uni.sections[11].offset:#x} "
          f"Sec22 +{uni.sections[22].offset:#x}")
    for action in actions:
        for line in trace(uni, action):
            print(line)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
