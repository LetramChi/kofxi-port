#!/usr/bin/env python3
"""Audit the structural directory and cue-table shape of UNI Sec18."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys


def parse_sec18(data: bytes) -> dict | None:
    if len(data) < 0x1C or struct.unpack_from("<H", data, 0)[0] != 0x10:
        return None
    base = 0x10
    rel = [struct.unpack_from("<H", data, 0x10 + 2 * i)[0]
           for i in range(6)]
    offsets = [base + value for value in rel]
    if any(offset < 0x1C or offset >= len(data) for offset in offsets):
        return None
    if offsets != sorted(offsets):
        return None
    sizes = [(offsets[i + 1] if i < 5 else len(data)) - offsets[i]
             for i in range(6)]
    if any(size <= 0 for size in sizes):
        return None

    sub6 = data[offsets[5]:]
    if len(sub6) < 2:
        return None
    count = struct.unpack_from("<H", sub6, 0)[0]
    table_end = 2 + count * 2
    if count == 0 or table_end > len(sub6):
        return None
    cue_offsets = [struct.unpack_from("<H", sub6, 2 + 2 * i)[0]
                   for i in range(count)]
    valid_offsets = (cue_offsets == sorted(cue_offsets) and
                     all(table_end <= offset < len(sub6)
                         for offset in cue_offsets))
    cue_lengths = []
    terminated = 0
    if valid_offsets:
        for i, start in enumerate(cue_offsets):
            end = cue_offsets[i + 1] if i + 1 < count else len(sub6)
            chunk = sub6[start:end]
            cue_lengths.append(len(chunk))
            if 0xFF in chunk:
                terminated += 1
    return {
        "section_size": len(data),
        "directory_relative_offsets": rel,
        "subtable_offsets": offsets,
        "subtable_sizes": sizes,
        "sub6_count": count,
        "sub6_table_end": table_end,
        "sub6_offsets_valid": valid_offsets,
        "sub6_terminated_records": terminated,
        "sub6_record_length_histogram": dict(sorted(Counter(cue_lengths).items())),
    }


def audit(path: Path) -> dict:
    from pal_uni_parser import UNIFile
    uni = UNIFile.parse(path.read_bytes())
    if 18 not in uni.sections:
        return {"file": path.name, "status": "missing_section"}
    summary = parse_sec18(uni.sections[18].data)
    if summary is None:
        return {"file": path.name, "status": "invalid_section"}
    return {"file": path.name, "status": "analyzed", "summary": summary}


def report(results: list[dict], focus_file: str) -> str:
    focused = next((r for r in results if r.get("file") == focus_file), None)
    lines = ["# Auditoría estructural de Sec18", "",
             "La auditoría valida el directorio de seis sub-tablas y el índice",
             "de registros de la sub-tabla 6. No asigna significado a sus bytes.", ""]
    if focused and focused.get("status") == "analyzed":
        s = focused["summary"]
        lines += [f"## {focus_file}", "",
                  f"Sec18: {s['section_size']} bytes; subtabla 6: "
                  f"{s['sub6_count']} entradas; offsets válidos: "
                  f"{s['sub6_offsets_valid']}; registros con `0xFF`: "
                  f"{s['sub6_terminated_records']}.", "", "| Subtabla | Offset | Tamaño |",
                  "|---:|---:|---:|"]
        for i, (offset, size) in enumerate(zip(s["subtable_offsets"],
                                               s["subtable_sizes"]), 1):
            lines.append(f"| {i} | `0x{offset:X}` | `0x{size:X}` ({size}) |")
        lines += ["", "Longitudes de registros de subtabla 6:", "",
                  f"`{s['sub6_record_length_histogram']}", ""]
    analyzed = [r for r in results if r.get("status") == "analyzed"]
    valid_cues = [r for r in analyzed if r["summary"]["sub6_offsets_valid"]]
    lines += ["## Corpus", "",
              f"Sec18 válida: {len(analyzed)} de {len(results)} archivos; "
              f"subtabla 6 con offsets válidos: {len(valid_cues)}.", "",
              "Las diferencias de tamaño y de contador de subtabla 6 son datos",
              "para seleccionar capturas runtime. La relación con `player+0x208`",
              "y `player+0x250` sigue necesitando evidencia de consumo.", ""]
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
