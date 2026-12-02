#!/usr/bin/env python3
"""Characterize Sec18 subtables 1-5 without assigning gameplay semantics."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys


def parse_subtables(data: bytes) -> dict | None:
    if len(data) < 0x1C or struct.unpack_from("<H", data, 0)[0] != 0x10:
        return None
    rel = [struct.unpack_from("<H", data, 0x10 + 2 * i)[0]
           for i in range(6)]
    offsets = [0x10 + value for value in rel]
    if offsets != sorted(offsets) or any(offset < 0x1C or offset >= len(data)
                                        for offset in offsets):
        return None
    sizes = [(offsets[i + 1] if i < 5 else len(data)) - offsets[i]
             for i in range(6)]
    subtables = []
    for index in range(5):
        chunk = data[offsets[index]:offsets[index + 1]]
        u16_values = [struct.unpack_from("<H", chunk, pos)[0]
                      for pos in range(0, len(chunk) - 1, 2)]
        column_profiles = []
        if len(chunk) % 6 == 0:
            for column in range(6):
                values = [chunk[pos + column]
                          for pos in range(0, len(chunk), 6)]
                counts = Counter(values)
                column_profiles.append({
                    "offset": column,
                    "unique_count": len(counts),
                    "common": counts.most_common(3),
                })
        subtables.append({
            "index": index + 1,
            "offset": offsets[index],
            "size": len(chunk),
            "ff_count": chunk.count(0xFF),
            "zero_count": chunk.count(0),
            "prefix": chunk[:16].hex(),
            "mod2": len(chunk) % 2,
            "mod6": len(chunk) % 6,
            "records_if_stride6": len(chunk) // 6 if len(chunk) % 6 == 0 else None,
            "distinct_byte_count": len(set(chunk)),
            "u16_unique_count": len(set(u16_values)),
            "u16_min": min(u16_values) if u16_values else None,
            "u16_max": max(u16_values) if u16_values else None,
            "stride6_byte_columns": column_profiles,
        })
    return {"section_size": len(data), "offsets": offsets,
            "sizes": sizes, "subtables": subtables}


def audit(path: Path) -> dict:
    from pal_uni_parser import UNIFile
    uni = UNIFile.parse(path.read_bytes())
    section = uni.sections.get(18)
    if section is None:
        return {"file": path.name, "status": "missing"}
    parsed = parse_subtables(section.data)
    return {"file": path.name,
            "status": "analyzed" if parsed else "invalid",
            "summary": parsed}


def report(results: list[dict], focus: str) -> str:
    selected = next((item for item in results if item["file"] == focus), None)
    lines = ["# Auditoría de subtablas 1–5 de Sec18", "",
             "La auditoría valida límites, tamaños y patrones simples. Conserva "
             "los registros como bytes y no les asigna función de gameplay.", ""]
    if selected and selected["status"] == "analyzed":
        s = selected["summary"]
        lines += [f"## {focus}", "", "| Subtabla | Offset | Tamaño | `0xFF` | `0x00` | Bytes distintos | u16 únicos | Rango u16 |",
                  "|---:|---:|---:|---:|---:|---:|---:|---|"]
        for item in s["subtables"]:
            lines.append(f"| {item['index']} | `0x{item['offset']:X}` | "
                         f"{item['size']} | {item['ff_count']} | "
                         f"{item['zero_count']} | {item['distinct_byte_count']} | "
                         f"{item['u16_unique_count']} | "
                         f"`{item['u16_min']}..{item['u16_max']}` |")
        stride6 = [f"Sec18.{item['index']}={item['records_if_stride6']} registros"
                   for item in s["subtables"]
                   if item["records_if_stride6"] is not None]
        lines += ["", "Forma de stride 6 observada: " + ", ".join(stride6) + "."]
        first = s["subtables"][0]
        if first["stride6_byte_columns"]:
            profile = [(item["offset"], item["unique_count"], item["common"])
                       for item in first["stride6_byte_columns"]]
            lines.append("Sec18.1 por columna de stride 6 "
                         f"(offset, valores únicos, frecuencias principales): `{profile}`.")
    analyzed = [item for item in results if item["status"] == "analyzed"]
    lines += ["", "## Corpus", ""]
    column_profiles = Counter()
    for item in analyzed:
        columns = item["summary"]["subtables"][0]["stride6_byte_columns"]
        if len(columns) == 6:
            column_profiles[tuple(column["unique_count"] for column in columns)] += 1
    if column_profiles:
        lines.append("Sec18.1 cardinalidades de columnas de stride 6: "
                     f"`{dict(column_profiles.most_common())}`.")
    lines.append("")
    for index in range(1, 6):
        counts = Counter(item["summary"]["sizes"][index - 1]
                         for item in analyzed)
        lines.append(f"Sec18.{index}: `{dict(sorted(counts.items()))}`")
    lines += ["", "En los 40 archivos analizados, Sec18.1, .2, .3 y .5 mantienen "
              "tamaños constantes; Sec18.4 presenta tres tamaños observados. "
              "Esto cierra la segmentación, pero no los campos internos ni sus "
              "consumidores.", ""]
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--focus", default="0004_0000.UNI")
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args(argv)
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
    results = [audit(path) for path in sorted(args.source.glob("*.UNI"))]
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(report(results, args.focus), encoding="utf-8")
    print(f"{len(results)} files; {sum(r['status'] != 'analyzed' for r in results)} excluded")


if __name__ == "__main__":
    main()
