#!/usr/bin/env python3
"""Inventory Section 3 offset tables and candidate sequence payloads."""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from collections import Counter
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile, parse_animation_sequences  # noqa: E402


def audit(root: Path) -> dict:
    rows = []
    excluded = []
    for path in sorted(root.rglob("*.UNI")):
        raw = path.read_bytes()
        try:
            uni = UNIFile.parse(raw)
        except (ValueError, struct.error) as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        sec = uni.sections.get(3)
        if sec is None:
            excluded.append({"file": path.name, "reason": "missing Sec3"})
            continue
        data = sec.data
        offsets = []
        terminator = None
        pos = 0
        while pos + 2 <= len(data):
            value = struct.unpack_from("<H", data, pos)[0]
            if value == 0xFFFF:
                terminator = pos
                break
            offsets.append(value)
            pos += 2
        valid_offsets = all(0 <= off < len(data) for off in offsets)
        monotonic = all(a < b for a, b in zip(offsets, offsets[1:]))
        subtables = []
        for index, start in enumerate(offsets):
            end = offsets[index + 1] if index + 1 < len(offsets) else len(data)
            size = max(0, end - start)
            subtables.append({
                "index": index,
                "offset": start,
                "size": size,
                "records_stride6": size // 6,
                "remainder_stride6": size % 6,
                "sha1": hashlib.sha1(data[start:end]).hexdigest() if 0 <= start <= end <= len(data) else None,
            })
        sequences = parse_animation_sequences(data)
        frame_capacity = len(uni.frame_offsets)
        seq_rows = []
        for seq in sequences:
            candidates = seq.frame_indices
            seq_rows.append({
                "index": seq.index,
                "offset": seq.offset,
                "size": seq.size,
                "sha1": hashlib.sha1(seq.raw_data).hexdigest(),
                "byte_min": min(candidates) if candidates else None,
                "byte_max": max(candidates) if candidates else None,
                "bytes_below_sec10_frame_count": sum(v < frame_capacity for v in candidates),
                "bytes_equal_ff": sum(v == 0xFF for v in candidates),
            })
        rows.append({
            "file": path.relative_to(root).as_posix(),
            "sha256": hashlib.sha256(raw).hexdigest(),
            "sec3_size": len(data),
            "offset_table_bytes": terminator if terminator is not None else None,
            "offset_count": len(offsets),
            "terminator": terminator is not None,
            "offsets_valid": valid_offsets,
            "offsets_monotonic": monotonic,
            "sec10_frame_count": frame_capacity,
            "subtables": subtables,
            "sequences": seq_rows,
        })
    return {
        "files": len(rows),
        "rows": rows,
        "excluded": excluded,
        "offset_count_distribution": dict(Counter(row["offset_count"] for row in rows)),
        "caveat": "Los bytes de cada payload se reportan como candidatos a índices; la tabla no demuestra por sí sola su semántica ni alcanzabilidad.",
    }


def markdown(report: dict) -> str:
    out = [
        "# Auditoría de secuencias de Sec3",
        "",
        "Inventario de la tabla u16 de offsets y de los payloads que apunta.",
        "Los payloads se conservan como bytes candidatos; la comparación con Sec10 es numérica. El subíndice 4 se muestra además como posible tabla de registros de 6 bytes por la evidencia de su consumidor.",
        "",
        "| Archivo | Bytes Sec3 | Sec10 | Secuencias | Terminador | Offsets válidos | Monótonos | Bytes candidatos < Sec10 |",
        "|---|---:|---:|---:|---|---|---|---:|",
    ]
    for row in report["rows"]:
        candidates = sum(s["bytes_below_sec10_frame_count"] for s in row["sequences"])
        out.append(f"| `{row['file']}` | {row['sec3_size']} | {row['sec10_frame_count']} | {row['offset_count']} | "
                   f"{'sí' if row['terminator'] else 'no'} | {'sí' if row['offsets_valid'] else 'no'} | "
                   f"{'sí' if row['offsets_monotonic'] else 'no'} | {candidates} |")
    out += ["", f"Archivos auditados: **{report['files']}**.",
            "La columna `bytes candidatos < Sec10` no prueba que todos esos bytes sean frames: sólo muestra que el valor cabría en el conteo parseado de Sec10.",
            "", "## Subíndice 4", "",
            "El consumidor estático usa el offset de la entrada 4 y multiplica un índice por 6. En Ash y en la variante reducida, esa región mide 96 bytes, es decir, 16 registros completos de 6 bytes.",
            "", "| Archivo | Offset | Bytes | Registros de 6 | Resto |", "|---|---:|---:|---:|---:|"]
    for row in report["rows"]:
        sub = next((item for item in row["subtables"] if item["index"] == 4), None)
        if sub:
            out.append(f"| `{row['file']}` | `0x{sub['offset']:X}` | {sub['size']} | {sub['records_stride6']} | {sub['remainder_stride6']} |")
    out += [
            "", "## Límites", "",
            "Los payloads se obtienen entre offsets consecutivos y el fin de Sec3. Sólo el subíndice 4 tiene aquí un consumidor que demuestra registros de 6 bytes; hace falta seguir los demás consumidores y contrastar una acción ejecutada para separar índices de frame, controles y otros datos.",
            "", "## Exclusiones", ""]
    out += [f"- `{row['file']}`: {row['reason']}" for row in report["excluded"]]
    return "\n".join(out) + "\n"


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path)
    ap.add_argument("--json", type=Path)
    ap.add_argument("--report", type=Path)
    args = ap.parse_args()
    result = audit(args.root)
    if args.json:
        args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    if args.report:
        args.report.write_text(markdown(result), encoding="utf-8")
    if not args.json and not args.report:
        print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
