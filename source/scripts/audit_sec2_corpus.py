#!/usr/bin/env python3
"""Inventory Sec2 sizes and compare the observed 256/320-byte variants."""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from collections import Counter
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile  # noqa: E402


def _region(data: bytes, start: int, end: int) -> dict:
    chunk = data[start:end]
    words = list(struct.unpack(f"<{len(chunk) // 2}H", chunk)) if len(chunk) % 2 == 0 else []
    return {
        "offset": start,
        "size": len(chunk),
        "sha1": hashlib.sha1(chunk).hexdigest(),
        "nonzero_bytes": sum(value != 0 for value in chunk),
        "ff_bytes": sum(value == 0xFF for value in chunk),
        "nonzero_nonff_bytes": sum(value not in (0, 0xFF) for value in chunk),
        "u16_distinct": len(set(words)),
        "u16_min": min(words) if words else None,
        "u16_max": max(words) if words else None,
    }


def audit(root: Path) -> dict:
    rows = []
    excluded = []
    for path in sorted(root.rglob("*.UNI")):
        try:
            uni = UNIFile.parse(path.read_bytes())
        except (ValueError, struct.error) as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        sec = uni.sections.get(2)
        if sec is None:
            excluded.append({"file": path.name, "reason": "missing Sec2"})
            continue
        data = sec.data
        header = list(struct.unpack_from("<4H", data, 0)) if len(data) >= 8 else []
        row = {
            "file": path.relative_to(root).as_posix(),
            "size": len(data),
            "header_u16": header,
            "header_expected": header == [8, 104, 200, 216],
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "regions": [],
        }
        if len(data) >= 216:
            for start, end in ((0, 8), (8, 104), (104, 200), (200, 216), (216, len(data))):
                row["regions"].append(_region(data, start, end))
        rows.append(row)
    sizes = Counter(row["size"] for row in rows)
    return {
        "files_with_sec2": len(rows),
        "size_counts": dict(sorted(sizes.items())),
        "header_counts": {
            ",".join(str(value) for value in key): count
            for key, count in Counter(tuple(row["header_u16"]) for row in rows).items()
        },
        "rows": rows,
        "excluded": excluded,
        "caveat": "Las fronteras son estructurales; la extensión de 320 B no recibe semántica por tamaño o ceros.",
    }


def markdown(report: dict) -> str:
    out = [
        "# Auditoría de variantes de Sec2",
        "",
        "Inventario estructural del tamaño de Sec2 y comparación de la variante de 320 bytes.",
        "Los offsets son relativos a Sec2 y no se convierten en nombres físicos.",
        "",
        "## Corpus",
        "",
        "| Tamaño | Archivos |",
        "|---:|---:|",
    ]
    for size, count in report["size_counts"].items():
        out.append(f"| {size} | {count} |")
    out += ["", f"Archivos con Sec2: **{report['files_with_sec2']}**.",
            f"Excluidos por parseo o ausencia: **{len(report['excluded'])}**.", "",
            "## Regiones observadas", "",
            "La muestra normal usa `0x08/0x68/0xC8/0xD8` como fronteras. La última fila es la cola desde `0xD8`.",
            "", "| Archivo | Tamaño | Cabecera | Cola desde `0xD8` | No-cero | No-cero distinto de `0xFF` | `0xFF` |", "|---|---:|---|---:|---:|---:|---:|"]
    for row in report["rows"]:
        tail = row["regions"][-1] if row["regions"] else {}
        out.append(f"| `{row['file']}` | {row['size']} | {'sí' if row['header_expected'] else 'no'} | "
                   f"{tail.get('size', 0)} | {tail.get('nonzero_bytes', 0)} | "
                   f"{tail.get('nonzero_nonff_bytes', 0)} | {tail.get('ff_bytes', 0)} |")
    out += ["", "## Lectura conservadora", "",
            "Los 40 archivos de 256 bytes comparten las cuatro fronteras observadas y una cola de 40 bytes.",
            "`0083_0028.UNI` conserva esas fronteras, pero tiene una cola de 104 bytes: es una variante estructural aislada y pertenece al grupo reducido sin Sec1, Sec6–9, Sec13–16, Sec18–20.",
            "En esa cola no hay bytes distintos de `0x00`/`0xFF`; esto la hace compatible con extensión de relleno o reserva, pero no lo demuestra. No se incorpora al modelo de registros de 96/96 bytes ni se interpreta como parámetros físicos hasta encontrar un consumidor o una segunda muestra.",
            "", "## Cruce con los consumidores conocidos", "",
            "El getter `0x8C0BC7F0` devuelve `Sec2_base + u16[índice]`. La ruta de D114",
            "que sí tiene llamada directa al consumidor `0x8C0BC848` fija `r5 = 1` en",
            "`0x8C07D448` y, por tanto, resuelve el bloque que comienza en `+0x68`; después",
            "lee registros de seis bytes dentro de ese bloque. Esa ruta no selecciona la",
            "entrada 3 (`+0xD8`) donde empieza la cola extendida de la variante de 320 bytes.",
            "El barrido lineal tampoco encontró una llamada directa ni un pool que apunte",
            "a `0x8C0BC890`, pero las llamadas indirectas no quedan descartadas.", "",
            "Los 64 bytes adicionales de `0083_0028.UNI` no participan en la cadena",
            "D114→BC848 demostrada; no se puede afirmar todavía que sean globalmente no",
            "usados sin resolver los callers indirectos o capturarlos en runtime.",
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
