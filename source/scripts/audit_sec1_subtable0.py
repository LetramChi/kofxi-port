#!/usr/bin/env python3
"""Audit Sec1[0] entries used by the DCE38 filter and D114 index path."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile  # noqa: E402


def parse_entries(data: bytes) -> dict:
    if len(data) < 10:
        raise ValueError("Sec1 is shorter than five offsets")
    offsets = struct.unpack_from("<5H", data)
    start, end = offsets[0], offsets[1]
    if not 0 <= start <= end <= len(data) or (end - start) % 2:
        raise ValueError("invalid Sec1[0] span")
    words = struct.unpack_from("<%dH" % ((end - start) // 2), data, start)
    entries = []
    for index, value in enumerate(words):
        if value == 0xFFFF:
            break
        entries.append({"index": index, "value": value,
                        "high_byte": value >> 8, "low_byte": value & 0xFF})
    else:
        raise ValueError("Sec1[0] has no 0xFFFF terminator")
    count4 = struct.unpack_from("<H", data, offsets[4])[0]
    for entry in entries:
        entry["high_byte_in_subtable4"] = entry["high_byte"] < count4
    return {"offset": start, "span": end - start, "entries": entries,
            "count4": count4, "terminator_index": len(entries)}


def audit(root: Path) -> dict:
    rows = []
    excluded = []
    for path in sorted(root.rglob("*.UNI")):
        try:
            uni = UNIFile.parse(path.read_bytes())
        except (ValueError, struct.error) as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        section = uni.sections.get(1)
        if section is None:
            continue
        try:
            parsed = parse_entries(section.data)
        except ValueError as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        rows.append({"file": path.relative_to(root).as_posix(), **parsed})
    entries = [entry for row in rows for entry in row["entries"]]
    invalid = [
        {"file": row["file"], "index": entry["index"], "value": entry["value"],
         "count4": row["count4"]}
        for row in rows for entry in row["entries"]
        if not entry["high_byte_in_subtable4"]
    ]
    return {
        "files": len(rows), "rows": rows, "excluded": excluded,
        "summary": {
            "files": len(rows), "entries": len(entries),
            "terminators": sum(row["terminator_index"] is not None for row in rows),
            "high_byte_within_subtable4": sum(entry["high_byte_in_subtable4"] for entry in entries),
            "high_byte_outside_subtable4": len(invalid),
            "low_byte_distribution": dict(Counter(entry["low_byte"] for entry in entries)),
            "invalid_high_bytes": invalid,
        },
        "limit": "Sec1[0] se interpreta aquí como la lista que el caller estático recorre y filtra; el significado del low_byte y la alcanzabilidad de cada entrada siguen abiertos.",
    }


def markdown(result: dict) -> str:
    s = result["summary"]
    ash = next((row for row in result["rows"] if row["file"] == "0004_0000.UNI"), None)
    lines = [
        "# Auditoría de Sec1[0]",
        "",
        "Sec1[0] como lista `u16` delimitada por `0xFFFF`, según el filtro estático del caller de D114.",
        "",
        f"Archivos: **{s['files']}**; entradas antes del centinela: **{s['entries']}**.",
        f"Entradas cuyo byte alto cae dentro del conteo de Sec1[4]: **{s['high_byte_within_subtable4']}**; fuera: **{s['high_byte_outside_subtable4']}**.",
        "",
        "## Forma observada",
        "",
        "El caller recorre `Sec1[0]` en pasos de 2 bytes hasta `0xFFFF`, aplica `(entry & (0x80 >> filtro))` y usa `entry >> 8` como índice para la ruta hacia Sec1[4]. Este informe mide esa relación sin asignar nombre al filtro.",
        "",
        "Distribución del byte bajo: `" + str(s["low_byte_distribution"]) + "`.",
        "",
        "## Ash",
        "",
    ]
    if ash:
        lines += [f"Ash tiene `{len(ash['entries'])}` entradas, `count4={ash['count4']}` y terminador en el índice `{ash['terminator_index']}`.",
                  "", "Valores antes del terminador:", "", "`" + ", ".join(f"0x{entry['value']:04X}" for entry in ash["entries"]) + "`", ""]
    lines += ["## Excepciones", ""]
    if s["invalid_high_bytes"]:
        lines += [f"- `{item['file']}` índice `{item['index']}`: valor `0x{item['value']:04X}`, byte alto `{item['value'] >> 8}`, `count4={item['count4']}`." for item in s["invalid_high_bytes"]]
    else:
        lines.append("No hay bytes altos fuera del conteo de Sec1[4].")
    lines += ["", "## Límite", "", result["limit"], ""]
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    parser.add_argument("--json", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    result = audit(args.root)
    args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(markdown(result), encoding="utf-8")
    print(json.dumps(result["summary"], indent=2))


if __name__ == "__main__":
    main()
