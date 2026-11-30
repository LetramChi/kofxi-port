#!/usr/bin/env python3
"""Cross the Sec5 action dispatch with Sec4 opcode families.

This is a static link between tables.  A linked Sec4 entry is not proof of
runtime execution; entries without a link remain candidates for auxiliary or
system routes.
"""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys


def parse_sec4(data: bytes) -> list[list[int]]:
    if len(data) < 2:
        return []
    count = struct.unpack_from("<H", data, 0)[0]
    base = 2 + count * 2
    if count == 0 or base > len(data):
        return []
    offsets = [base + struct.unpack_from("<H", data, 2 + i * 2)[0]
               for i in range(count)]
    if any(x < base or x >= len(data) for x in offsets) or offsets != sorted(offsets):
        return []
    return [[struct.unpack_from("<H", data, pos)[0]
             for pos in range(start, offsets[i + 1] if i + 1 < count else len(data), 2)]
            for i, start in enumerate(offsets)]


def parse_sec5(data: bytes) -> list[dict]:
    if len(data) < 0x16:
        return []
    capacity = struct.unpack_from("<H", data, 0x10)[0]
    count = capacity - 1 if capacity else 0
    if count <= 0 or 0x16 + count * 4 > len(data):
        return []
    return [{"action_id": action,
             "sec4_entry": struct.unpack_from("<H", data, 0x16 + action * 4)[0],
             "type": data[0x18 + action * 4],
             "slot": data[0x19 + action * 4]}
            for action in range(count)]


def audit(path: Path) -> dict:
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
    from pal_uni_parser import UNIFile
    uni = UNIFile.parse(path.read_bytes())
    if not {4, 5} <= uni.sections.keys():
        return {"file": path.name, "status": "missing_section"}
    scripts = parse_sec4(uni.sections[4].data)
    dispatch = parse_sec5(uni.sections[5].data)
    if not scripts or not dispatch:
        return {"file": path.name, "status": "invalid_section"}
    linked_entries = set()
    rows = []
    for item in dispatch:
        entry = item["sec4_entry"]
        valid = entry < len(scripts)
        opcodes = [word for word in scripts[entry] if word >> 8 == 0xA0] if valid else []
        if valid:
            linked_entries.add(entry)
        rows.append({**item, "sec4_entry_valid": valid,
                     "opcodes": [f"0x{word:04X}" for word in opcodes]})
    all_entries = set(range(len(scripts)))
    return {"file": path.name, "status": "analyzed", "rows": rows,
            "summary": {
                "action_count": len(dispatch), "sec4_count": len(scripts),
                "linked_entry_count": len(linked_entries),
                "unlinked_entry_count": len(all_entries - linked_entries),
                "invalid_dispatch_count": sum(not row["sec4_entry_valid"] for row in rows),
                "linked_opcode_counts": dict(sorted(Counter(
                    opcode for row in rows for opcode in row["opcodes"]).items())),
                "linked_opcode_families": sorted({opcode for row in rows for opcode in row["opcodes"]}),
                "linked_entries": sorted(linked_entries),
                "unlinked_entries": sorted(all_entries - linked_entries),
                "type_counts": dict(sorted(Counter(row["type"] for row in rows).items())),
            }}


def report(results: list[dict], focus: str) -> str:
    selected = next((row for row in results if row["file"] == focus), None)
    lines = ["# Cruce estático Sec5 → Sec4", "",
             "El cruce vincula actionID con entradas Sec4. No demuestra que una",
             "acción haya sido ejecutada; las entradas sin vínculo quedan abiertas.", ""]
    if selected and selected["status"] == "analyzed":
        s = selected["summary"]
        lines += [f"## {focus}", "", f"Actions: {s['action_count']}; entradas Sec4: "
                  f"{s['sec4_count']}; entradas enlazadas: **{s['linked_entry_count']}**; "
                  f"sin enlace: **{s['unlinked_entry_count']}**; entradas Sec5 inválidas: "
                  f"{s['invalid_dispatch_count']}.", "", "| Opcode | Apariciones en acciones enlazadas |",
                  "|---|---:|"]
        for opcode, count in s["linked_opcode_counts"].items():
            lines.append(f"| `{opcode}` | {count} |")
        lines += ["", f"Entradas Sec4 sin enlace: `{s['unlinked_entries']}`", ""]
    analyzed = [row for row in results if row["status"] == "analyzed"]
    lines += ["## Corpus", "", "| Archivo | Actions | Sec4 | Enlazadas | Sin enlace | Familias A0xx enlazadas |",
              "|---|---:|---:|---:|---:|---:|"]
    for row in analyzed:
        s = row["summary"]
        lines.append(f"| `{row['file']}` | {s['action_count']} | {s['sec4_count']} | "
                     f"{s['linked_entry_count']} | {s['unlinked_entry_count']} | "
                     f"{len(s['linked_opcode_families'])} |")
    lines += ["", "Las entradas enlazadas son la cadena primaria observable en las tablas.",
              "Las entradas sin enlace pueden pertenecer a rutas auxiliares, sistema",
              "o dispatch indirecto; no se clasifican como basura.", ""]
    return "\n".join(lines)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--focus", default="0004_0000.UNI")
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args()
    results = [audit(path) for path in sorted(args.source.glob("*.UNI"))]
    args.json.write_text(json.dumps(results, indent=2) + "\n")
    args.report.write_text(report(results, args.focus))
    print(f"{len(results)} files; {sum(row['status'] != 'analyzed' for row in results)} excluded")


if __name__ == "__main__":
    main()
