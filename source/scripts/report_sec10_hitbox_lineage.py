#!/usr/bin/env python3
"""Report Section 10 hitbox definitions and candidate slot inheritance.

``hitbox_mask`` says which slots have a six-byte definition in the record;
``hitbox_active`` says which slots are active for that record.  When an active
slot is absent from the definition mask, this report labels it ``inherited``
and carries the previous definition forward for inspection.  That is a
candidate runtime model, not a new semantic claim: the report also exposes
active slots with no effective definition so they can be checked in Flycast.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def bit_slots(mask: int) -> list[int]:
    return [slot for slot in range(8) if mask & (1 << slot)]


def box_dict(box) -> dict:
    return {
        "slot": box.slot,
        "box_id": box.box_id,
        "visual_param": box.visual_param,
        "x_center": box.x_center,
        "y_center": box.y_center,
        "collision_half_h": box.collision_half_h,
        "collision_half_w": box.collision_half_w,
    }


def lineage(records) -> list[dict]:
    previous: dict[int, dict] = {}
    previous_active: set[int] = set()
    rows = []
    for seq, record in enumerate(records):
        defined = {box.slot: box_dict(box) for box in record.hitboxes}
        defined_slots = set(defined)
        active_slots = set(bit_slots(record.hitbox_active))
        effective = dict(previous)
        effective.update(defined)
        inherited = sorted(active_slots - defined_slots)
        added = sorted(active_slots - previous_active)
        removed = sorted(previous_active - active_slots)
        changed = sorted(slot for slot in defined_slots
                         if slot in previous and previous[slot] != defined[slot])
        missing = sorted(slot for slot in active_slots if slot not in effective)
        rows.append({
            "seq": seq,
            "record_offset": record.offset,
            "frame_id": record.frame_id,
            "duration": record.duration,
            "hitbox_mask": record.hitbox_mask,
            "hitbox_active": record.hitbox_active,
            "defined_slots": sorted(defined_slots),
            "active_slots": sorted(active_slots),
            "inherited_slots": inherited,
            "added_slots": added,
            "removed_slots": removed,
            "changed_definition_slots": changed,
            "effective_missing_slots": missing,
            "defined": [defined[slot] for slot in sorted(defined)],
            "effective_active": [effective[slot] for slot in sorted(active_slots)
                                  if slot in effective],
        })
        previous = effective
        previous_active = active_slots
    return rows


def selected_animations(uni: UNIFile, anim_ids: set[int] | None,
                        action_id: int | None) -> list:
    animations = {a.anim_id: a for a in parse_animation_table(
        uni.sections[10].data)}
    if action_id is not None:
        from audit_sec5_sec19 import parse_sec4, parse_sec5
        dispatch = parse_sec5(uni.sections[5].data)
        scripts = parse_sec4(uni.sections[4].data)
        if not 0 <= action_id < len(dispatch):
            raise ValueError(f"actionID fuera de Sec5: {action_id}")
        entry = dispatch[action_id]["sec4_entry"]
        anim_ids = set(scripts[entry]) if entry < len(scripts) else set()
    if anim_ids is None:
        return [animations[key] for key in sorted(animations)]
    return [animations[key] for key in sorted(anim_ids) if key in animations]


def build_report(path: Path, anim_ids: set[int] | None = None,
                 action_id: int | None = None) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    if 10 not in uni.sections:
        raise ValueError(f"{path}: falta Sec10")
    animations = selected_animations(uni, anim_ids, action_id)
    return {
        "file": path.name,
        "section": 10,
        "model": "candidate-definition-carry-forward",
        "caveat": "inherited slots require runtime confirmation; no gameplay names are inferred",
        "action_id": action_id,
        "animations": [{
            "anim_id": animation.anim_id,
            "record_count": len(animation.records),
            "records": lineage(animation.records),
        } for animation in animations],
    }


def markdown(report: dict) -> str:
    lines = ["# Linaje de hitboxes de Sec10", "",
             f"- Archivo: `{report['file']}`",
             f"- Modelo: `{report['model']}`",
             f"- Advertencia: {report['caveat']}", "",
             "`defined` procede de `hitbox_mask`; `active` procede de "
             "`hitbox_active`. Un slot activo sin definición en el registro "
             "actual se marca como `inherited` y se arrastra sólo como vista "
             "de depuración.", ""]
    for animation in report["animations"]:
        lines += [f"## animID {animation['anim_id']}", "",
                  "| seq | frame | mask | active | defined | inherited | added | removed | changed | missing |",
                  "|---:|---:|---:|---:|---|---|---|---|---|---|"]
        for row in animation["records"]:
            lines.append(
                f"| {row['seq']} | {row['frame_id']} | `0x{row['hitbox_mask']:02X}` "
                f"| `0x{row['hitbox_active']:02X}` | {row['defined_slots']} "
                f"| {row['inherited_slots']} | {row['added_slots']} "
                f"| {row['removed_slots']} | {row['changed_definition_slots']} "
                f"| {row['effective_missing_slots']} |")
        lines.append("")
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("uni", type=Path)
    ap.add_argument("--anim-id", type=lambda value: int(value, 0), action="append")
    ap.add_argument("--action-id", type=int)
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args()
    report = build_report(args.uni, set(args.anim_id) if args.anim_id else None,
                          args.action_id)
    args.json.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n",
                         encoding="utf-8")
    args.report.write_text(markdown(report), encoding="utf-8")
    print(json.dumps({"file": report["file"],
                      "animations": len(report["animations"]),
                      "records": sum(a["record_count"] for a in report["animations"])},
                     ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
