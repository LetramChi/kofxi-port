#!/usr/bin/env python3
"""Characterize the eleven words in Sec1's observed 22-byte records."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile  # noqa: E402
from uni_sec2_routes import selected_rows  # noqa: E402


def field_stats(rows: list[dict]) -> list[dict]:
    result = []
    for index in range(11):
        values = [row["words"][index] for row in rows]
        result.append({
            "word": index,
            "records": len(values),
            "distinct": len(set(values)),
            "zero": sum(value == 0 for value in values),
            "ff": sum(value == 0xFFFF for value in values),
            "min": min(values) if values else None,
            "max": max(values) if values else None,
        })
    return result


def audit(root: Path) -> dict:
    all_rows = []
    selected = []
    files = []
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
        data = section.data
        if len(data) < 10:
            excluded.append({"file": path.name, "reason": "Sec1 shorter than five offsets"})
            continue
        offsets = struct.unpack_from("<5H", data)
        start = offsets[4]
        if not (start + 2 <= len(data)):
            excluded.append({"file": path.name, "reason": "invalid fifth Sec1 offset"})
            continue
        count = struct.unpack_from("<H", data, start)[0]
        expected_end = start + 2 + count * 22
        if expected_end > len(data):
            excluded.append({"file": path.name, "reason": "Sec1 record span exceeds section"})
            continue
        name = path.relative_to(root).as_posix()
        files.append(name)
        for record in range(count):
            pos = start + 2 + record * 22
            all_rows.append({"file": name, "record": record,
                             "offset": pos,
                             "words": list(struct.unpack_from("<11H", data, pos))})
        if {1, 2, 3} <= uni.sections.keys() and len(uni.sections[2].data) == 256:
            selected_records = {row["sec1_record"] for row in
                                selected_rows(data, uni.sections[2].data, uni.sections[3].data)}
            selected.extend(row for row in all_rows if row["file"] == name
                            and row["record"] in selected_records)
    ash = [row for row in all_rows if row["file"] == "0004_0000.UNI"]
    return {
        "files": files,
        "excluded": excluded,
        "summary": {
            "files": len(files),
            "records": len(all_rows),
            "selected_records": len(selected),
            "all_fields": field_stats(all_rows),
            "selected_fields": field_stats(selected),
            "ash_fields": field_stats(ash),
        },
        "ash_records": ash,
        "limit": "Las cardinalidades, rangos y ceros describen el layout observado; no asignan unidades ni significado de gameplay a ningún word.",
    }


def markdown(result: dict) -> str:
    summary = result["summary"]
    lines = [
        "# Auditoría de campos de Sec1",
        "",
        "Caracterización de los 11 `u16` de los registros de 22 bytes.",
        "",
        f"Archivos: **{summary['files']}**; registros Sec1: **{summary['records']}**; registros dentro de la ruta Sec1→Sec3→Sec2: **{summary['selected_records']}**.",
        "",
        "## Estadística del corpus",
        "",
        "| Word | Distintos | Cero | `0xFFFF` | Mínimo | Máximo |",
        "|---:|---:|---:|---:|---:|---:|",
    ]
    for row in summary["all_fields"]:
        lines.append(f"| {row['word']} | {row['distinct']} | {row['zero']} | {row['ff']} | "
                     f"`0x{row['min']:04X}` | `0x{row['max']:04X}` |")
    lines += [
        "",
        "`word[0]`, `word[2]` y `word[5]` son los campos con uso directo ya documentado por la ruta estática. La tabla muestra que los demás words sí varían en el corpus, pero la variación por sí sola no demuestra su consumidor.",
        "",
        "## Ash",
        "",
        "| Word | Distintos | Cero | Mínimo | Máximo |",
        "|---:|---:|---:|---:|---:|",
    ]
    for row in summary["ash_fields"]:
        lines.append(f"| {row['word']} | {row['distinct']} | {row['zero']} | `0x{row['min']:04X}` | `0x{row['max']:04X}` |")
    lines += [
        "",
        "En Ash, `word[3]`, `word[6]`, `word[8]`, `word[9]` y `word[10]` son cero en los 30 registros; esto es una propiedad de esta muestra y no se generaliza al corpus.",
        "",
        "## Límite",
        "",
        result["limit"],
        "",
    ]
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
    print(json.dumps({key: result["summary"][key]
                      for key in ("files", "records", "selected_records")}, indent=2))


if __name__ == "__main__":
    main()
