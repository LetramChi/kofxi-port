#!/usr/bin/env python3
"""Inventory the nested offset-table shape of UNI Section 17.

The first u16 is the byte length of the outer offset table and is also the
first offset.  0xFFFF entries are absent slots.  This audit names spans by
their observed position only; it does not assign gameplay semantics.
"""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys


def _u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def _table(data: bytes, start: int, end: int) -> dict:
    if start + 2 > end:
        return {"valid": False, "reason": "truncated length"}
    table_bytes = _u16(data, start)
    if table_bytes < 2 or table_bytes % 2 or start + table_bytes > end:
        return {"valid": False, "table_bytes": table_bytes}
    count = table_bytes // 2
    values = [_u16(data, start + 2 * i) for i in range(count)]
    offsets = [value for value in values if value != 0xFFFF]
    valid = (offsets == sorted(offsets) and
             all(start + table_bytes <= start + value < end for value in offsets))
    spans = []
    if valid:
        for i, offset in enumerate(offsets):
            next_offset = offsets[i + 1] if i + 1 < len(offsets) else end - start
            spans.append({"offset": start + offset, "size": next_offset - offset})
    return {"valid": valid, "table_bytes": table_bytes, "count": count,
            "values": values, "sentinels": values.count(0xFFFF),
            "offsets": [start + value for value in offsets], "spans": spans}


def parse_sec17(data: bytes) -> dict:
    if len(data) < 2:
        return {"valid": False, "reason": "truncated section"}
    table_bytes = _u16(data, 0)
    if table_bytes < 2 or table_bytes % 2:
        return {"valid": False, "reason": "invalid outer table length"}
    outer = _table(data, 0, len(data))
    if not outer["valid"]:
        return {"valid": False, "outer": outer}
    spans = outer["spans"]
    consumer_contract = []
    for span in spans:
        start = span["offset"]
        end = start + span["size"]
        nested = _table(data, start, end)
        span["first_u16"] = _u16(data, start)
        span["nested_table"] = nested if nested["valid"] else None
        span["preview"] = data[start:min(end, start + 24)].hex()
        contract = {
            "row_index": len(consumer_contract),
            "span_offset": start,
            "span_size": span["size"],
            # Alternative Sec17 routes read row_base + byte_offset directly.
            "alternate_max_byte_offset": max(0, span["size"] - 1),
            "nested_rows": [],
        }
        if nested["valid"]:
            for nested_index, nested_span in enumerate(nested["spans"]):
                contract["nested_rows"].append({
                    "index": nested_index,
                    "offset": nested_span["offset"],
                    "size": nested_span["size"],
                    "max_byte_offset": max(0, nested_span["size"] - 1),
                })
        consumer_contract.append(contract)
    return {"valid": True, "size": len(data), "outer": outer,
            "spans": spans,
            "consumer_contract": consumer_contract,
            "principal_span_sizes": [span["size"] for span in spans[:3]]}


def audit(path: Path) -> dict:
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
    from pal_uni_parser import UNIFile
    uni = UNIFile.parse(path.read_bytes())
    section = uni.sections.get(17)
    if section is None:
        return {"file": path.name, "status": "missing"}
    result = parse_sec17(section.data)
    return {"file": path.name, "status": "analyzed" if result["valid"] else "invalid",
            "summary": result}


def report(results: list[dict], focus: str) -> str:
    selected = next((item for item in results if item["file"] == focus), None)
    lines = ["# Auditoría estructural de Sec17", "",
             "La auditoría separa el directorio externo de Sec17 y sus spans internos.",
             "Los nombres `principal`, `metadatos` y `cola` describen posición",
             "observada, no semántica de gameplay.", ""]
    if selected and selected["status"] == "analyzed":
        s = selected["summary"]
        lines += [f"## {focus}", "", f"Tamaño: **{s['size']}** bytes; tabla externa: "
                  f"`0x{s['outer']['table_bytes']:X}` bytes; entradas: "
                  f"{s['outer']['count']}; sentinelas: {s['outer']['sentinels']}.", "",
                  "| Span | Offset | Tamaño | Primer u16 | Tabla anidada |",
                  "|---|---:|---:|---:|---|"]
        for i, span in enumerate(s["spans"]):
            nested = span["nested_table"]
            nested_text = (f"sí (`0x{nested['table_bytes']:X}`)" if nested else "no")
            label = ("principal-1" if i == 0 else
                     "metadatos" if i == 1 else
                     "principal-2" if i == 2 else "cola")
            lines.append(f"| {label} | `0x{span['offset']:X}` | {span['size']} | "
                         f"`0x{span['first_u16']:04X}` | {nested_text} |")
        lines += ["", "### Capacidades del lector Sec17", "",
                  "`object+0xEC` se pasa como desplazamiento de byte al lector. "
                  "La tabla siguiente describe sólo límites estructurales; no "
                  "prueba que una acción concreta alcance cada fila.", "",
                  "| Fila | Span | Máximo ruta directa | Máximo ruta alternativa |",
                  "|---:|---:|---:|---:|"]
        for contract in s["consumer_contract"]:
            direct = (max((row["max_byte_offset"] for row in contract["nested_rows"]),
                          default="—"))
            lines.append(f"| {contract['row_index']} | `{contract['span_size']}` B | "
                         f"{direct} | {contract['alternate_max_byte_offset']} |")
        lines.append("")
    analyzed = [item for item in results if item["status"] == "analyzed"]
    shapes = Counter(tuple(item["summary"]["principal_span_sizes"])
                     for item in analyzed)
    lines += ["## Corpus", "", f"Analizados: **{len(analyzed)}** de **{len(results)}** archivos.", "",
              "| Tamaños de los tres primeros spans | Archivos |", "|---|---:|"]
    for shape, count in sorted(shapes.items(), key=lambda pair: (pair[0], pair[1])):
        lines.append(f"| `{shape}` | {count} |")
    lines += ["", "La captura de Ash documenta una lectura de `Sec17_base+8`, que es",
              "el inicio del primer span de esta auditoría. El inventario no asigna",
              "los spans a estados, frames o registros de gameplay sin otro consumidor.", ""]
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
    print(f"{len(results)} files; {sum(item['status'] != 'analyzed' for item in results)} excluded")


if __name__ == "__main__":
    main()
