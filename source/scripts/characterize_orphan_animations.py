#!/usr/bin/env python3
"""Describe static Sec10 signatures for reachable and orphan animations."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402
from audit_sec5_sec19 import parse_sec4, parse_sec5  # noqa: E402


def _counter(records, field: str) -> dict[str, int]:
    return {str(value): count for value, count in
            Counter(getattr(record, field) for record in records).most_common()}


def characterize(animations, reachable_ids: set[int], descriptor_count: int | None = None) -> dict:
    groups = {
        "reachable": [a for a in animations if a.anim_id in reachable_ids],
        "orphan": [a for a in animations if a.anim_id not in reachable_ids],
    }
    result = {"total_animations": len(animations), "groups": {}}
    for name, group in groups.items():
        records = [record for animation in group for record in animation.records]
        special = ([record for record in records
                    if getattr(record, "frame_id", -1) >= descriptor_count]
                   if descriptor_count is not None else [])
        result["groups"][name] = {
            "animations": len(group),
            "frame_count": dict(sorted(Counter(len(a.records) for a in group).items())),
            "state": _counter(records, "state"),
            "flags": _counter(records, "flags"),
            "flags2": _counter(records, "flags2"),
            "flags3": _counter(records, "flags3"),
            "xflags": _counter(records, "xflags"),
            "with_extra_records": sum(bool(r.extra) for r in records),
            "with_attack_box": sum(
                any(box.box_id >= 0x20 for box in r.hitboxes)
                for r in records
            ),
            "frame_id_outside_local_pool": len(special),
            "outside_frame_ids": dict(sorted(Counter(
                record.frame_id for record in special).items())),
            "outside_animation_ids": sorted({
                animation.anim_id for animation in group
                if any(getattr(record, "frame_id", -1) >= descriptor_count
                       for record in animation.records)
            }) if descriptor_count is not None else [],
        }
    return result


def audit(path: Path) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    if not {4, 5, 10} <= uni.sections.keys():
        return {"file": path.name, "status": "missing_section"}
    animations = parse_animation_table(uni.sections[10].data)
    scripts = parse_sec4(uni.sections[4].data)
    reachable = set()
    for row in parse_sec5(uni.sections[5].data):
        if row["sec4_entry"] < len(scripts):
            reachable.update(anim for anim in scripts[row["sec4_entry"]]
                             if 0 <= anim < len(animations))
    return {"file": path.name, "status": "analyzed",
            "summary": characterize(animations, reachable,
                                      len(uni.tile_descriptors))}


def report(results: list[dict], focus_file: str) -> str:
    focused = next((r for r in results if r.get("file") == focus_file), None)
    lines = ["# Caracterización de animaciones fuera de la cadena Sec5", "",
             "Este informe clasifica por firmas estáticas de Sec10. `orphan`",
             "significa que el animID no apareció al recorrer Sec5→Sec4; no implica",
             "que la animación sea descartable ni que su significado esté resuelto.", ""]
    if focused and focused.get("status") == "analyzed":
        lines += [f"## {focus_file}", ""]
        summary = focused["summary"]
        lines.append(f"Sec10 contiene {summary['total_animations']} animaciones.")
        for name in ("reachable", "orphan"):
            group = summary["groups"][name]
            lines += ["", f"### {name}", "",
                      f"Animaciones: {group['animations']}; registros: "
                      f"{sum(int(k) * v for k, v in group['frame_count'].items())}.",
                      f"Distribución de longitud: `{group['frame_count']}`.",
                      f"Registros con `extra`: {group['with_extra_records']}; "
                      f"registros con boxID >= 0x20: {group['with_attack_box']}.",
                      f"`frame_id` fuera del pool local: "
                      f"{group['frame_id_outside_local_pool']}; "
                      f"animaciones afectadas: `{group['outside_animation_ids']}`.",
                      "", "Firmas de registros (frecuencia):", "",
                      "| Campo | Valores más frecuentes |", "|---|---|"]
            for field in ("state", "flags", "flags2", "flags3", "xflags"):
                values = list(group[field].items())[:12]
                lines.append(f"| `{field}` | `{dict(values)}` |")
    analyzed = [r for r in results if r.get("status") == "analyzed"]
    lines += ["", "## Cobertura del corpus", "",
              f"Archivos analizados con Sec4/Sec5/Sec10: {len(analyzed)} de "
              f"{len(results)}.",
              "La comparación sirve para seleccionar capturas: primero deben "
              "probarse huérfanas con firmas poco comunes y rutas de sistema; "
              "ninguna firma recibe un nombre semántico solo por esta medición.", ""]
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--focus", default="0004_0000.UNI")
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args(argv)
    results = [audit(p) for p in sorted(args.source.glob("*.UNI"))]
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(report(results, args.focus), encoding="utf-8")
    print(f"{len(results)} files; {sum(r.get('status') != 'analyzed' for r in results)} excluded")


if __name__ == "__main__":
    main()
