#!/usr/bin/env python3
"""Link documented runtime action probes to Ash Sec5/Sec4 entries."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

try:
    from audit_sec4_action_links import parse_sec4, parse_sec5
except ModuleNotFoundError:
    from scripts.audit_sec4_action_links import parse_sec4, parse_sec5


RUNTIME_ACTIONS = [
    {"action_id": 11, "label": "salto normal", "status": "positive",
     "evidence": "docs/research/runtime/ash-sec10-8000-reader.md"},
    {"action_id": 20, "label": "high jump", "status": "positive",
     "evidence": "docs/research/runtime/ash-sec10-8000-reader.md"},
    {"action_id": 35, "label": "backdash", "status": "positive",
     "evidence": "docs/research/runtime/ash-sec10-8064-reader.md"},
    {"action_id": 89, "label": "standing LP", "status": "positive",
     "evidence": "docs/research/runtime/ash-sec10-8011-reader.md"},
    {"action_id": 95, "label": "standing HP", "status": "positive",
     "evidence": "docs/research/runtime/ash-sec10-8000-long-reader.md"},
    {"action_id": 160, "label": "standing E / Blow-Off", "status": "positive",
     "evidence": "docs/research/runtime/ash-sec10-0020-reader.md"},
    {"action_id": 208, "label": "Germinal", "status": "negative",
     "evidence": "docs/research/runtime/ash-sec10-03c4-negative.md"},
]


def _anim_ids(words: list[int]) -> list[int]:
    return [words[i + 1] for i, word in enumerate(words[:-1])
            if word == 0xA001]


def audit(path: Path, actions: list[dict] = RUNTIME_ACTIONS) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    if not {4, 5} <= uni.sections.keys():
        return {"file": path.name, "status": "missing_section"}
    scripts = parse_sec4(uni.sections[4].data)
    dispatch = parse_sec5(uni.sections[5].data)
    by_action = {row["action_id"]: row for row in dispatch}
    rows = []
    for probe in actions:
        item = by_action.get(probe["action_id"])
        if item is None:
            rows.append({**probe, "found": False})
            continue
        entry = item["sec4_entry"]
        words = scripts[entry] if entry < len(scripts) else []
        opcodes = [f"0x{word:04X}" for word in words if word >> 8 == 0xA0]
        rows.append({**probe, "found": True, "sec4_entry": entry,
                     "sec4_entry_valid": entry < len(scripts),
                     "type": item["type"], "slot": item["slot"],
                     "opcodes": opcodes, "opcode_families": sorted(set(opcodes)),
                     "anim_ids": _anim_ids(words)})
    return {"file": path.name, "status": "analyzed", "rows": rows}


def report(result: dict) -> str:
    lines = ["# Acciones runtime documentadas → Sec4 de Ash", "",
             "El vínculo estático identifica la entrada Sec4 asociada al actionID.",
             "`positive` significa que la captura alcanzó la ruta descrita;",
             "`negative` conserva el intento documentado sin convertirlo en ejecución confirmada.", "",
             "| actionID | Acción | Estado runtime | Sec4 | A001 / animID | Familias opcode | Evidencia |",
             "|---:|---|---|---:|---|---|---|"]
    for row in result.get("rows", []):
        if not row["found"]:
            lines.append(f"| {row['action_id']} | {row['label']} | {row['status']} | no encontrado | — | — | `{row['evidence']}` |")
            continue
        lines.append(f"| {row['action_id']} | {row['label']} | {row['status']} | {row['sec4_entry']} | "
                     f"`{row['anim_ids']}` | `{row['opcode_families']}` | `{row['evidence']}` |")
    lines += ["", "La presencia de un opcode en esta tabla prueba que pertenece a la entrada",
              "estáticamente enlazada con una acción observada; no prueba por sí sola",
              "la semántica de cada opcode ni la ejecución de todos los pasos de la entrada.", ""]
    return "\n".join(lines)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--focus", default="0004_0000.UNI")
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args()
    results = [audit(path) for path in sorted(args.source.glob("*.UNI"))]
    selected = next((r for r in results if r["file"] == args.focus), None)
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(report(selected or {"rows": []}), encoding="utf-8")
    print(f"{len(results)} files; focus={args.focus}")


if __name__ == "__main__":
    main()
