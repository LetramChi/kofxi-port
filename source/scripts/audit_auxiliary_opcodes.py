#!/usr/bin/env python3
"""Compare the structural A0xx opcode census across Sec4, Sec6 and Sec8."""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(ROOT / "src"))
from audit_sec4_opcodes import census, parse_sec4_entries  # noqa: E402
from pal_uni_parser import UNIFile  # noqa: E402


def audit(root: Path) -> dict:
    sections = {4: [], 6: [], 8: []}
    excluded = []
    for path in sorted(root.rglob("*.UNI")):
        try:
            uni = UNIFile.parse(path.read_bytes())
        except ValueError as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        for sid in sections:
            if sid not in uni.sections:
                continue
            entries = parse_sec4_entries(uni.sections[sid].data)
            if not entries:
                excluded.append({"file": path.name, "section": sid, "reason": "invalid_script_table"})
                continue
            sections[sid].append({"file": path.relative_to(root).as_posix(),
                                  "summary": census(entries)})
    summary = {}
    for sid, rows in sections.items():
        opcodes = Counter()
        arities = defaultdict(Counter)
        for row in rows:
            s = row["summary"]
            opcodes.update({key: value for key, value in s["opcode_counts"].items()})
            for opcode, widths in s["observed_operand_spans"].items():
                arities[opcode].update({int(width): count for width, count in widths.items()})
        summary[str(sid)] = {
            "files": len(rows),
            "entries": sum(row["summary"]["entries"] for row in rows),
            "terminators": sum(row["summary"]["terminators"] for row in rows),
            "entries_without_A05C": sum(row["summary"]["entries_without_A05C"] for row in rows),
            "opcodes": dict(sorted(opcodes.items(), key=lambda item: int(item[0], 16))),
            "arities": {opcode: dict(sorted(widths.items())) for opcode, widths in sorted(arities.items())},
        }
    sets = {sid: set(summary[str(sid)]["opcodes"]) for sid in sections}
    return {"sections": summary,
            "opcode_sets": {"sec4_and_sec6": sorted(sets[4] & sets[6]),
                            "sec6_only": sorted(sets[6] - sets[4]),
                            "sec8_only": sorted(sets[8] - sets[4]),
                            "sec4_only": sorted(sets[4] - sets[6] - sets[8])},
            "excluded": excluded,
            "caveat": "A05C y las aridades describen layout observado; no prueban que las entradas auxiliares se ejecuten ni que un opcode tenga la misma semántica en secciones distintas."}


def markdown(report: dict) -> str:
    out = ["# Censo estructural de Sec6/Sec8", "",
           "Comparación de las tablas auxiliares con el layout A0xx observado en Sec4.",
           "Las aridades son spans estructurales y no nombres de gameplay.", "",
           "| Sección | Archivos | Entradas | `A05C` | Sin `A05C` | Opcodes |", "|---:|---:|---:|---:|---:|---:|"]
    for sid in (4, 6, 8):
        s = report["sections"][str(sid)]
        out.append(f"| {sid} | {s['files']} | {s['entries']} | {s['terminators']} | {s['entries_without_A05C']} | {len(s['opcodes'])} |")
    out += ["", "## Familias propias", "",
            f"Opcodes de Sec6 ausentes en Sec4: `{report['opcode_sets']['sec6_only']}`.",
            f"Opcodes de Sec8 ausentes en Sec4: `{report['opcode_sets']['sec8_only']}`.",
            f"Opcodes de Sec4 ausentes tanto en Sec6 como Sec8: `{report['opcode_sets']['sec4_only']}`.",
            "", "## Aridades observadas", "",
            "| Sección | Opcode | Veces | Aridades |", "|---:|---|---:|---|"]
    for sid in (4, 6, 8):
        s = report["sections"][str(sid)]
        for opcode, count in s["opcodes"].items():
            out.append(f"| {sid} | `{opcode}` | {count} | `{s['arities'][opcode]}` |")
    out += ["", "## Lectura", "",
            "Sec6 y Sec8 comparten una gramática estructural A0xx con Sec4 cuando aparecen las mismas palabras y spans. Las familias exclusivas quedan como candidatos de comandos auxiliares; no se les asigna significado hasta seguir el dispatcher `+0x10/+0x18` o capturar una lectura runtime.",
            "", "## Límite", "", report["caveat"], ""]
    return "\n".join(out)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path)
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args()
    result = audit(args.root)
    args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(markdown(result) + "\n", encoding="utf-8")
    print(json.dumps({sid: {k: v for k, v in value.items() if k not in ("opcodes", "arities")} for sid, value in result["sections"].items()}, indent=2))


if __name__ == "__main__":
    main()
