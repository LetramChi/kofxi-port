#!/usr/bin/env python3
"""Audit the static Sec5 action dispatch and Sec19 category tables."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def parse_sec5(data: bytes) -> list[dict]:
    if len(data) < 0x16:
        return []
    # The first directory block starts at +0x10 and stores capacity 643:
    # one header slot followed by 642 action records. Some variants append a
    # second block; its bytes are not part of the primary action dispatch.
    capacity = struct.unpack_from("<H", data, 0x10)[0]
    count = capacity - 1 if capacity >= 1 else 0
    if 0x16 + count * 4 > len(data):
        return []
    return [{"action_id": action,
             "sec4_entry": struct.unpack_from("<H", data, 0x16 + action * 4)[0],
             "type": data[0x18 + action * 4],
             "slot": data[0x19 + action * 4]}
            for action in range(count)]


def parse_sec4(data: bytes) -> list[list[int]]:
    if len(data) < 2:
        return []
    count = struct.unpack_from("<H", data)[0]
    base = 2 + count * 2
    if count == 0 or base > len(data) or base + count * 2 > len(data):
        return []
    offsets = [base + struct.unpack_from("<H", data, 2 + i * 2)[0]
               for i in range(count)]
    if any(x < base or x >= len(data) for x in offsets):
        return []
    result = []
    for i, start in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < len(offsets) else len(data)
        ids = []
        for pos in range(start, max(start, end - 3), 2):
            if struct.unpack_from("<H", data, pos)[0] == 0xA001:
                ids.append(struct.unpack_from("<H", data, pos + 2)[0])
        result.append(ids)
    return result


def parse_sec19(data: bytes, count: int) -> list[list[int]]:
    if len(data) < 0x14:
        return [[] for _ in range(count)]
    base = struct.unpack_from("<H", data)[0]
    result = []
    for action in range(count):
        p = base + 2 + action * 2
        if p + 2 > len(data):
            result.append([])
            continue
        target = base + struct.unpack_from("<H", data, p)[0]
        values = []
        while target < len(data) and len(values) < 32 and data[target] != 0xFF:
            values.append(data[target])
            target += 1
        result.append(values)
    return result


def audit(path: Path) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    required = {4, 5, 10, 19}
    if not required <= uni.sections.keys():
        return {"file": path.name, "status": "missing_section"}
    dispatch = parse_sec5(uni.sections[5].data)
    scripts = parse_sec4(uni.sections[4].data)
    categories = parse_sec19(uni.sections[19].data, len(dispatch))
    animations = {a.anim_id for a in parse_animation_table(uni.sections[10].data)}
    rows = []
    referenced = set()
    for row in dispatch:
        entry = row["sec4_entry"]
        ids = scripts[entry] if entry < len(scripts) else []
        parsed = [anim for anim in ids if anim in animations]
        referenced.update(parsed)
        rows.append({**row, "sec4_entry_valid": entry < len(scripts),
                     "anim_ids": ids, "parsed_anim_ids": parsed,
                     "categories": categories[row["action_id"]]})
    return {"file": path.name, "status": "analyzed", "dispatch": rows,
            "summary": {
                "dispatch_count": len(dispatch), "sec4_count": len(scripts),
                "sec5_size": len(uni.sections[5].data),
                "sec5_extra_bytes": len(uni.sections[5].data) - (0x16 + len(dispatch) * 4),
                "categories_with_values": sum(bool(x) for x in categories),
                "type_counts": dict(sorted(Counter(r["type"] for r in rows).items())),
                "slot_counts": dict(sorted(Counter(r["slot"] for r in rows).items())),
                "type_with_parsed_anims": dict(sorted(Counter(
                    r["type"] for r in rows if r["parsed_anim_ids"]).items())),
                "type_without_parsed_anims": dict(sorted(Counter(
                    r["type"] for r in rows if not r["parsed_anim_ids"]).items())),
                "invalid_sec4_entries": sum(not r["sec4_entry_valid"] for r in rows),
                "actions_with_parsed_anims": sum(bool(r["parsed_anim_ids"]) for r in rows),
                "actions_without_parsed_anims": sum(not r["parsed_anim_ids"] for r in rows),
                "referenced_anim_ids": len(referenced),
                "total_anim_ids": len(animations),
                "orphan_anim_ids": len(animations - referenced),
                "category_values": sorted({v for group in categories for v in group}),
            }}


def report(results: list[dict]) -> str:
    good = [r for r in results if r.get("status") == "analyzed"]
    lines = ["# Auditoría Sec5/Sec19 por personaje", "",
             "La auditoría mide referencias estáticas. La ejecución runtime solo",
             "está validada por las capturas documentadas en `uni-animations.md`.", "",
             f"Archivos analizados: {len(results)}; con Sec4/Sec5/Sec10/Sec19: {len(good)}.", "",
             "| Archivo | Dispatch | Tipos | Slots | Con anim | Sin anim | Anim refs | Huérfanas | Categorías |",
             "|---|---:|---|---|---:|---:|---:|---:|---:|"]
    for r in good:
        s = r["summary"]
        lines.append(f"| {r['file']} | {s['dispatch_count']} | `{s['type_counts']}` | `{s['slot_counts']}` | "
                     f"{s['actions_with_parsed_anims']} | {s['actions_without_parsed_anims']} | "
                     f"{s['referenced_anim_ids']} | {s['orphan_anim_ids']} | `{s['category_values']}` |")
    missing = [r["file"] for r in results if r.get("status") != "analyzed"]
    if missing:
        lines += ["", "Archivos excluidos por secciones ausentes: " + ", ".join(missing) + "."]
    lines += ["", "## Interpretación", "",
              "Sec5 permite derivar una entrada Sec4 por actionID y Sec19 permite",
              "derivar la lista de categorías del mismo actionID. Que una entrada",
              "tenga tipo 0 o que una acción quede sin animID estático no implica",
              "que sea basura: puede ser una fase alcanzada por código, una ruta de",
              "sistema o una familia todavía no localizada.", ""]
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args(argv)
    results = [audit(p) for p in sorted(args.source.glob("*.UNI"))]
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(report(results), encoding="utf-8")
    print(f"{len(results)} files; {sum(r.get('status') != 'analyzed' for r in results)} excluded")


if __name__ == "__main__":
    main()
