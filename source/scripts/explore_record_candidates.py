#!/usr/bin/env python3
"""Vuelca los candidatos estáticos de una acción (Sec10 + Sec5 + Sec4).

Para cada acción, imprime las animaciones a las que apunta (Sec5 → Sec4),
y de cada frame: la máscara de cajas, los `descriptor_index`, los "extras" por
descriptor y los campos de cada caja.  Es la herramienta de exploración del
Sec10; el derivado bueno vive en `scripts/derive_hitbox_records.py` (el byte 0
de la caja de ataque es el registro de daño).
"""
from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from src.pal_uni_parser import (  # noqa: E402
    UNIFile, parse_animation_table, param_records, damage_record_table,
)
from webapp.kofxi_web.etl.extractors import (  # noqa: E402
    parse_sec5_dispatch, parse_sec4_animids,
)

UNI_FILES = {
    "ash": "0044_0014.UNI", "ralf": "0044_0005.UNI", "momoko": "0044_0026.UNI",
    "oswald": "0044_0011.UNI", "terry": "0044_0002.UNI", "kim": "0044_0009.UNI",
    "elizabeth": "0044_0020.UNI", "shen-woo": "0044_0023.UNI",
    "gato": "0044_0007.UNI", "ryo": "0044_0016.UNI",
}


def load(name: str):
    path = ROOT / "fs_extracted" / UNI_FILES[name]
    return UNIFile.parse(path.read_bytes())


def action_candidates(uni, action: int) -> dict:
    """Los candidatos estáticos al registro de daño de una acción."""
    dispatch = parse_sec5_dispatch(uni.sections[5].data)
    entry_anims = parse_sec4_animids(uni.sections[4].data)
    if action >= len(dispatch):
        return {"error": "accion fuera de rango"}
    entry, typ, slot = dispatch[action]
    anim_ids = entry_anims[entry] if entry < len(entry_anims) else []
    anims = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
    out = {"action": action, "sec4_entry": entry, "type": typ, "slot": slot,
           "anim_ids": anim_ids, "frames": []}
    for anim_id in anim_ids:
        anim = anims.get(anim_id)
        if anim is None:
            continue
        for index, record in enumerate(anim.records):
            boxes = []
            for hb in record.hitboxes:
                boxes.append({
                    "slot": hb.slot, "box_id": hb.box_id,
                    "extra1": hb.extra1, "extra2": hb.extra2,
                    "visual": hb.visual_param,
                })
            out["frames"].append({
                "anim": anim_id, "frame": index,
                "descriptor_index": record.descriptor_index,
                "descriptor_extras": list(record.descriptor_extras),
                "flags3": record.flags3,
                "hitbox_mask": record.hitbox_mask,
                "hitbox_active": record.hitbox_active,
                "boxes": boxes,
                "extra": list(record.extra),
            })
    return out


def main() -> int:
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--character", default="ash")
    parser.add_argument("--action", type=int, action="append", default=None)
    parser.add_argument("--pairs", type=Path,
                        help="JSON con los pares medidos (scripts/measure_action_record_map.py --save)")
    args = parser.parse_args()

    uni = load(args.character)
    measured: dict[int, list[int]] = {}
    if args.pairs and args.pairs.exists():
        data = json.loads(args.pairs.read_text())
        for action, records in (data.get(args.character) or {}).items():
            measured[int(action)] = records
    actions = args.action if args.action else sorted(measured)
    for action in actions:
        info = action_candidates(uni, action)
        print(f"=== {args.character} acción {action}: {info.get('anim_ids')} "
              f"(entrada {info.get('sec4_entry')}, tipo {info.get('type')})")
        if args.pairs and action in measured:
            print(f"    registro medido: {measured[action]}")
        for frame in info.get("frames", []):
            print(f"    anim {frame['anim']:3d} frame {frame['frame']:2d} "
                  f"desc_index {frame['descriptor_index']:2d} "
                  f"extras {frame['descriptor_extras']} "
                  f"flags3 {frame['flags3']:5d} mask {frame['hitbox_mask']:02X} "
                  f"active {frame['hitbox_active']:02X}")
            print(f"        boxes {frame['boxes']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
