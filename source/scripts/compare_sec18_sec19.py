#!/usr/bin/env python3
"""Compare the indirect record tables in Sec18.6 and Sec19."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys


def parse_indirect_records(data: bytes, table_start: int) -> list[bytes] | None:
    if table_start < 0 or table_start + 2 > len(data):
        return None
    count = struct.unpack_from("<H", data, table_start)[0]
    table_end = 2 + 2 * count
    if count == 0 or table_start + table_end > len(data):
        return None
    offsets = [struct.unpack_from("<H", data, table_start + 2 + 2 * i)[0]
               for i in range(count)]
    if (offsets != sorted(offsets) or
            any(table_end <= offset < len(data) - table_start
                for offset in offsets) is False):
        return None
    records = []
    for i, offset in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < count else len(data) - table_start
        chunk = data[table_start + offset:table_start + end]
        # Both tables use FF as the logical record terminator. Ignore variant
        # tail bytes after it when comparing record content.
        if 0xFF in chunk:
            chunk = chunk[:chunk.index(0xFF) + 1]
        records.append(chunk)
    return records


def _is_empty(record: bytes) -> bool:
    return not record or record[0] == 0xFF


def compare(sec18: bytes, sec19: bytes) -> dict | None:
    if len(sec18) < 0x1C or len(sec19) < 2:
        return None
    sub6 = 0x10 + struct.unpack_from("<H", sec18, 0x1A)[0]
    sec19_base = struct.unpack_from("<H", sec19, 0)[0]
    left = parse_indirect_records(sec18, sub6)
    right = parse_indirect_records(sec19, sec19_base)
    if left is None or right is None:
        return None
    n = min(len(left), len(right))
    pairs = list(zip(left[:n], right[:n]))
    return {
        "sec18_count": len(left),
        "sec19_count": len(right),
        "compared_action_ids": n,
        "exact_records": sum(a == b for a, b in pairs),
        "exact_nonempty_records": sum(a == b and not _is_empty(a)
                                       for a, b in pairs),
        "both_empty_records": sum(_is_empty(a) and _is_empty(b)
                                   for a, b in pairs),
        "same_first_byte_nonempty": sum(
            not _is_empty(a) and not _is_empty(b) and a[0] == b[0]
            for a, b in pairs),
        "sec18_nonempty": sum(not _is_empty(a) for a in left),
        "sec19_nonempty": sum(not _is_empty(b) for b in right),
        "sec18_length_histogram": dict(sorted(Counter(map(len, left)).items())),
        "sec19_length_histogram": dict(sorted(Counter(map(len, right)).items())),
    }


def audit(path: Path) -> dict:
    from pal_uni_parser import UNIFile
    uni = UNIFile.parse(path.read_bytes())
    if 18 not in uni.sections or 19 not in uni.sections:
        return {"file": path.name, "status": "missing_section"}
    summary = compare(uni.sections[18].data, uni.sections[19].data)
    if summary is None:
        return {"file": path.name, "status": "invalid_tables"}
    return {"file": path.name, "status": "analyzed", "summary": summary}


def report(results: list[dict], focus_file: str) -> str:
    focused = next((r for r in results if r.get("file") == focus_file), None)
    lines = ["# Comparación estructural Sec18.6 y Sec19", "",
             "La comparación usa el mismo índice de actionID cuando ambas tablas",
             "lo permiten. Una coincidencia en un registro `FF` vacío no cuenta",
             "como evidencia de que las tablas compartan semántica.", ""]
    if focused and focused.get("status") == "analyzed":
        s = focused["summary"]
        lines += [f"## {focus_file}", "",
                  f"Se compararon {s['compared_action_ids']} actionID: Sec18.6 "
                  f"tiene {s['sec18_count']} registros y Sec19 {s['sec19_count']}.",
                  f"Registros no vacíos: Sec18.6={s['sec18_nonempty']}, "
                  f"Sec19={s['sec19_nonempty']}.",
                  f"Coincidencias exactas totales: {s['exact_records']}; "
                  f"coincidencias exactas no vacías: "
                  f"{s['exact_nonempty_records']}.",
                  f"Coincidencias de primer byte entre registros no vacíos: "
                  f"{s['same_first_byte_nonempty']}.", "", "| Tabla | Histograma de longitudes |",
                  "|---|---|"]
        lines.append(f"| Sec18.6 | `{s['sec18_length_histogram']}` |")
        lines.append(f"| Sec19 | `{s['sec19_length_histogram']}` |")
    analyzed = [r for r in results if r.get("status") == "analyzed"]
    lines += ["", "## Corpus", "",
              f"Archivos comparables: {len(analyzed)} de {len(results)}.",
              "La ausencia de coincidencias no prueba por sí sola qué representa",
              "Sec18.6; sí impide reutilizar el parser de categorías Sec19 como si",
              "fuera suficiente. Queda pendiente validar sus consumidores runtime.", ""]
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
    print(f"{len(results)} files; {sum(r.get('status') != 'analyzed' for r in results)} excluded")


if __name__ == "__main__":
    main()
