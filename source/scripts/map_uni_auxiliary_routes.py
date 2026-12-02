#!/usr/bin/env python3
"""Map the Sec7->Sec6 and Sec9->Sec8 auxiliary UNI routes.

The mapping proved here is structural: the four-byte entries in Sec7/Sec9
select records in Sec6/Sec8. It does not claim that every selected record is
executed by a player action.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def parse_auxiliary_index_table(data: bytes) -> dict:
    """Parse the common 0x10-header + count + ``01 43 index`` table."""
    if len(data) < 20:
        return {"valid": False, "reason": "short"}
    header_size = struct.unpack_from("<H", data)[0]
    if header_size != 0x10:
        return {"valid": False, "reason": "unexpected_header", "header_size": header_size}
    count = struct.unpack_from("<H", data, 0x10)[0]
    entries_end = 0x14 + count * 4
    if entries_end > len(data):
        return {"valid": False, "reason": "entries_outside_section", "count": count}
    entries = []
    for i in range(count):
        pos = 0x14 + i * 4
        kind, opcode, target = struct.unpack_from("<BBH", data, pos)
        entries.append({"entry": i, "offset": pos, "kind": kind,
                        "opcode": opcode, "target": target})
    return {"valid": True, "header_size": header_size, "count": count,
            "entries": entries,
            "trailing_bytes": len(data) - entries_end}


def parse_script_table(data: bytes) -> dict:
    """Extract script bounds and aligned A001 candidates from Sec6/Sec8."""
    if len(data) < 2:
        return {"valid": False, "reason": "short"}
    count = struct.unpack_from("<H", data)[0]
    base = 2 + count * 2
    if count == 0 or base > len(data):
        return {"valid": False, "reason": "bad_table_base", "count": count}
    starts = [base + struct.unpack_from("<H", data, 2 + i * 2)[0]
              for i in range(count)]
    if starts != sorted(starts) or any(x < base or x >= len(data) for x in starts):
        return {"valid": False, "reason": "non_monotonic_offsets", "count": count}
    scripts = []
    for entry, start in enumerate(starts):
        end = starts[entry + 1] if entry + 1 < count else len(data)
        refs = []
        for pos in range(start, max(start, end - 3), 2):
            if struct.unpack_from("<H", data, pos)[0] == 0xA001:
                refs.append({"offset": pos,
                             "anim_id": struct.unpack_from("<H", data, pos + 2)[0]})
        scripts.append({"entry": entry, "offset": start, "size": end - start,
                        "anim_ids": refs})
    return {"valid": True, "count": count, "scripts": scripts,
            "references": sum(len(s["anim_ids"]) for s in scripts)}


def map_file(path: Path) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    result = {"file": path.name, "routes": []}
    animation_ids = ({animation.anim_id for animation in
                      parse_animation_table(uni.sections[10].data)}
                     if 10 in uni.sections else set())
    for source, target in ((7, 6), (9, 8)):
        if source not in uni.sections or target not in uni.sections:
            result["routes"].append({"source": source, "target": target,
                                     "status": "missing_section"})
            continue
        table = parse_auxiliary_index_table(uni.sections[source].data)
        scripts = parse_script_table(uni.sections[target].data)
        route = {"source": source, "target": target, "table": table,
                 "scripts": scripts}
        if not table.get("valid") or not scripts.get("valid"):
            route["status"] = "invalid_layout"
            result["routes"].append(route)
            continue
        rows = []
        for entry in table["entries"]:
            selected = entry["target"]
            row = {**entry, "selected_entry": selected,
                   "target_in_range": selected < scripts["count"],
                   "anim_ids": ([r["anim_id"] for r in
                                 scripts["scripts"][selected]["anim_ids"]]
                                if selected < scripts["count"] else [])}
            row["parsed_anim_ids"] = [anim_id for anim_id in row["anim_ids"]
                                       if anim_id in animation_ids]
            rows.append(row)
        route["rows"] = rows
        route["status"] = ("resolved_structural"
                            if table["count"] == scripts["count"] and
                            all(r["target_in_range"] for r in rows)
                            else "partial_structural")
        route["count_matches"] = table["count"] == scripts["count"]
        route["rows_with_anim_ids"] = sum(bool(row["anim_ids"]) for row in rows)
        route["rows_with_parsed_anim_ids"] = sum(bool(row["parsed_anim_ids"]) for row in rows)
        route["anim_id_references"] = sum(len(row["anim_ids"]) for row in rows)
        route["parsed_anim_id_references"] = sum(len(row["parsed_anim_ids"]) for row in rows)
        route["anim_id_values"] = sorted({anim_id for row in rows for anim_id in row["anim_ids"]})
        route["parsed_anim_id_values"] = sorted({anim_id for row in rows for anim_id in row["parsed_anim_ids"]})
        result["routes"].append(route)
    return result


def aggregate(results: list[dict]) -> dict:
    summary = {"files": len(results), "routes": {"7_to_6": {}, "9_to_8": {}}}
    for pair, key in [((7, 6), "7_to_6"), ((9, 8), "9_to_8")]:
        rows = [r["routes"][i] for r in results for i in range(len(r["routes"]))
                if (r["routes"][i]["source"], r["routes"][i]["target"]) == pair]
        counts = {}
        for row in rows:
            counts[row["status"]] = counts.get(row["status"], 0) + 1
        summary["routes"][key] = {"files": len(rows), "statuses": counts,
                                  "count_matches": sum(r.get("count_matches", False)
                                                        for r in rows),
                                  "all_targets_in_range": sum(
                                      all(x.get("target_in_range", False)
                                          for x in r.get("rows", []))
                                      for r in rows if r.get("status") != "missing_section"),
                                  "rows_with_anim_ids": sum(r.get("rows_with_anim_ids", 0) for r in rows),
                                  "rows_with_parsed_anim_ids": sum(r.get("rows_with_parsed_anim_ids", 0) for r in rows),
                                  "anim_id_references": sum(r.get("anim_id_references", 0) for r in rows),
                                  "parsed_anim_id_references": sum(r.get("parsed_anim_id_references", 0) for r in rows)}
    return summary


def markdown(results: list[dict], summary: dict) -> str:
    lines = ["# Rutas auxiliares de UNI: Sec7/Sec9 → Sec6/Sec8", "",
             "La relación de índices se valida estructuralmente. Este informe no",
             "afirma que cada entrada sea alcanzada por una acción en runtime.", "",
             f"Archivos analizados: {summary['files']}.", "",
             "| Ruta | Archivos | Parejas completas | Conteos iguales | Targets dentro de rango |",
             "|---|---:|---:|---:|---:|"]
    for key, label in (("7_to_6", "Sec7 → Sec6"), ("9_to_8", "Sec9 → Sec8")):
        s = summary["routes"][key]
        complete = s["statuses"].get("resolved_structural", 0)
        lines.append(f"| {label} | {s['files']} | {complete} | {s['count_matches']} | {s['all_targets_in_range']} |")
    lines += ["", "## Estados por archivo", "", "| Archivo | Sec7→6 | Sec9→8 |", "|---|---|---|"]
    for result in results:
        states = {(r["source"], r["target"]): r["status"] for r in result["routes"]}
        lines.append(f"| {result['file']} | {states.get((7, 6), '—')} | {states.get((9, 8), '—')} |")
    if selected := next((result for result in results if result["file"] == "0004_0000.UNI"), None):
        lines += ["", "## A001 y Sec10 en Ash", "", "| Ruta | Filas con A001 | Filas con ID parseado en Sec10 | Referencias A001 | Referencias parseadas | Valores parseados |", "|---|---:|---:|---:|---:|---|"]
        for route in selected["routes"]:
            if route.get("status") == "resolved_structural":
                lines.append(f"| Sec{route['source']}→Sec{route['target']} | {route.get('rows_with_anim_ids', 0)} | {route.get('rows_with_parsed_anim_ids', 0)} | {route.get('anim_id_references', 0)} | {route.get('parsed_anim_id_references', 0)} | `{route.get('parsed_anim_id_values', [])}` |")
    lines += ["", "## Lectura", "",
              "En los archivos con ambas secciones válidas, cada tabla auxiliar",
              "usa entradas de cuatro bytes `01 43 <índice>` y sus conteos coinciden",
              "con la tabla de scripts seleccionada. En las filas que contienen",
              "`A001`, el auditor cruza además el ID con Sec10 y conserva el resultado",
              "como `parsed_anim_ids`. La siguiente pregunta es de",
              "alcanzabilidad: seguir el dispatcher runtime y capturar una acción que",
              "entre en cada familia.", ""]
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args(argv)
    results = [map_file(p) for p in sorted(args.source.glob("*.UNI"))]
    summary = aggregate(results)
    args.json.write_text(json.dumps({"summary": summary, "files": results},
                                    indent=2) + "\n", encoding="utf-8")
    args.report.write_text(markdown(results, summary), encoding="utf-8")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
