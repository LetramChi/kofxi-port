#!/usr/bin/env python3
"""Compare two Section 10 animations, without inferring runtime semantics."""
from __future__ import annotations

import argparse
from dataclasses import asdict
from difflib import SequenceMatcher
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def snapshot(section: bytes, animation) -> dict:
    """Keep complete record spans, including bytes the parser leaves opaque."""
    records = []
    tick = 0
    for i, record in enumerate(animation.records):
        end = (animation.records[i + 1].offset if i + 1 < len(animation.records)
               else min(animation.offset + animation.size, len(section)))
        raw = section[record.offset:end]
        fields = asdict(record)
        fields.pop("offset")
        fields.pop("extra")
        fields["hitboxes"] = [
            {"slot": hb.slot, "box_id": hb.box_id,
             "visual_param": hb.visual_param, "x_center": hb.x_center,
             "y_center": hb.y_center, "collision_half_w": hb.collision_half_w,
             "collision_half_h": hb.collision_half_h}
            for hb in record.hitboxes]
        fields["draw_x"] = fields.pop("tile_ref") - 1024
        fields["draw_y"] = fields.pop("unknown14")
        # The parser scans record signatures, so compare ALL remaining bytes,
        # not only record.extra (which can omit a short final tail).
        tail_start = 20 + 6 * record.hitbox_mask.bit_count()
        fields["extra_raw"] = raw[tail_start:].hex()
        fields["unknown_header_3"] = raw[3]
        fields["unknown_header_6"] = raw[6]
        records.append({"seq": i, "tick": tick, "offset": record.offset,
                        "fields": fields, "raw_hex": raw.hex()})
        tick += record.duration
    return {"anim_id": animation.anim_id, "offset": animation.offset,
            "size": animation.size, "total_ticks": tick, "records": records}


def load_animation(path: Path, anim_id: int) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    section = uni.sections.get(10)
    if section is None:
        raise ValueError(f"{path}: no tiene sección 10")
    for animation in parse_animation_table(section.data):
        if animation.anim_id == anim_id:
            result = snapshot(section.data, animation)
            result["file"] = str(path)
            return result
    raise ValueError(f"{path}: animación {anim_id} sin registros parseables (vacía/alias/ausente)")


def compare(left: dict, right: dict) -> dict:
    a, b = left["records"], right["records"]
    matcher = SequenceMatcher(None, [r["fields"]["frame_id"] for r in a],
                              [r["fields"]["frame_id"] for r in b], autojunk=False)
    changes = []
    for _tag, i, end_i, j, end_j in matcher.get_opcodes():
        # Match identical sprite IDs; pair replacements in sequence order.
        # This is a descriptive alignment, not proof of equivalent game states.
        for n in range(max(end_i - i, end_j - j)):
            old = a[i + n] if i + n < end_i else None
            new = b[j + n] if j + n < end_j else None
            if old is not None and new is not None:
                fields = {key: {"before": old["fields"][key], "after": value}
                          for key, value in new["fields"].items()
                          if old["fields"][key] != value}
                if not fields and old["raw_hex"] == new["raw_hex"]:
                    continue
                kind = "changed"
            else:
                fields = {}
                kind = "inserted" if old is None else "deleted"
            changes.append({"kind": kind, "left": old, "right": new,
                            "fields": fields})
    def summary(value):
        return {k: v for k, v in value.items() if k != "records"} | {
            "record_count": len(value["records"])}
    return {"left": summary(left), "right": summary(right),
            "alignment": "frame_id; replacements paired by sequence order",
            "scope": "stored records; no action scripts, inherited boxes or runtime timing",
            "changes": changes}


def markdown(report: dict) -> str:
    a, b = report["left"], report["right"]
    lines = ["# Comparación offline de animaciones UNI", "",
             f"- A: `{a['file']}` · anim {a['anim_id']} · {a['record_count']} registros · {a['total_ticks']} ticks",
             f"- B: `{b['file']}` · anim {b['anim_id']} · {b['record_count']} registros · {b['total_ticks']} ticks",
             "", "Alineación por frame_id; sustituciones emparejadas por orden.",
             "Compara datos almacenados: los ticks son la suma de duraciones, no frame data del movimiento.",
             "No ejecuta scripts ni resuelve herencia de cajas entre animaciones.", "",
             f"Cambios: {len(report['changes'])}.", ""]
    for change in report["changes"]:
        def label(record):
            if record is None:
                return "—"
            return f"seq {record['seq']} / tick {record['tick']} / sprite {record['fields']['frame_id']}"
        lines.extend([f"## {change['kind']}: {label(change['left'])} → {label(change['right'])}", ""])
        if change["fields"]:
            for key, values in change["fields"].items():
                lines.append(f"- `{key}`: `{json.dumps(values['before'], ensure_ascii=False)}` → `{json.dumps(values['after'], ensure_ascii=False)}`")
        else:
            for side in ("left", "right"):
                if change[side] is not None:
                    lines.append(f"- {side} bytes: `{change[side]['raw_hex']}`")
        lines.append("")
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("uni", type=Path)
    parser.add_argument("left", type=lambda s: int(s, 0), help="animID, no actionID")
    parser.add_argument("right", type=lambda s: int(s, 0), help="animID, no actionID")
    parser.add_argument("--other-uni", type=Path, help="archivo de la animación derecha")
    parser.add_argument("--format", choices=("markdown", "json"), default="markdown")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        report = compare(load_animation(args.uni, args.left),
                         load_animation(args.other_uni or args.uni, args.right))
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    output = (json.dumps(report, indent=2, ensure_ascii=False) + "\n"
              if args.format == "json" else markdown(report))
    if args.output:
        args.output.write_text(output, encoding="utf-8")
    else:
        print(output, end="")


if __name__ == "__main__":
    main()
