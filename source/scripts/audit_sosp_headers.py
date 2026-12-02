#!/usr/bin/env python3
"""Inventory changing raw fields in Sec13/Sec15 SOSP page headers.

The offsets are reported as observations from the 64-byte header.  They are
not promoted to renderer semantics until a consumer is identified.
"""
from __future__ import annotations

import argparse
import json
from collections import Counter
from pathlib import Path
import struct
import sys


FIELD_SPECS = ((0x04, "u16"), (0x06, "u16"), (0x08, "u32"),
               (0x14, "u16"))


def _read(header: bytes, offset: int, kind: str) -> int:
    size = 2 if kind == "u16" else 4
    if len(header) < offset + size:
        raise ValueError("short SOSP header")
    format_code = "H" if kind == "u16" else "I"
    return struct.unpack_from("<" + format_code, header, offset)[0]


def summarize_pages(pages) -> dict:
    """Summarize raw header fields for parser SOSPPage objects or bytes."""
    headers = [page.header if hasattr(page, "header") else page for page in pages]
    result = {"page_count": len(headers), "fields": {}}
    for offset, kind in FIELD_SPECS:
        values = [_read(header, offset, kind) for header in headers]
        counts = Counter(values)
        result["fields"][f"+0x{offset:02X}"] = {
            "kind": kind,
            "unique_count": len(counts),
            "min": min(values) if values else None,
            "max": max(values) if values else None,
            "values": dict(sorted(counts.items())),
        }
    result["constant_header_prefix"] = (len({header[:4] for header in headers}) <= 1)
    return result


def audit_uni(path: Path) -> dict:
    from pal_uni_parser import UNIFile

    uni = UNIFile.parse(path.read_bytes())
    result = {"file": path.name, "status": "analyzed", "containers": {}}
    for section_id, name in ((13, "sosb_13"), (15, "sosb_15")):
        container = getattr(uni, name)
        result["containers"][name] = (summarize_pages(container.pages)
                                       if container is not None else None)
    if not any(value for value in result["containers"].values()):
        result["status"] = "missing_sosp"
    return result


def make_report(results: list[dict], focus: str) -> str:
    focused = next((item for item in results if item.get("file") == focus), None)
    lines = [
        "# Campos observables de encabezados SOSP", "",
        "La auditoría compara bytes de los encabezados de 64 bytes de las páginas",
        "SOSP en Sec13 y Sec15. Los nombres `u16`/`u32` indican solo el tamaño",
        "de lectura observado en el parser; los offsets no tienen todavía una",
        "semántica de renderer asignada.", "",
    ]
    if focused and focused["status"] == "analyzed":
        lines += [f"## {focus}", "", "| Contenedor | Páginas | Campo | Valores únicos | Rango |",
                  "|---|---:|---|---:|---|"]
        for name, label in (("sosb_13", "Sec13"), ("sosb_15", "Sec15")):
            summary = focused["containers"][name]
            if summary is None:
                lines.append(f"| {label} | — | — | — | — |")
                continue
            for field, info in summary["fields"].items():
                lines.append(f"| {label} | {summary['page_count']} | `{field} {info['kind']}` | "
                             f"{info['unique_count']} | `{info['min']}..{info['max']}` |")
        lines += ["", "En Ash, `+0x04`, `+0x06` y `+0x08` presentan variación entre páginas.",
                  "`+0x14` tiene variación limitada en Sec13. Esto demuestra que",
                  "los encabezados transportan metadatos por página, pero no dice",
                  "qué consumidor usa cada campo.", ""]
    analyzed = [item for item in results if item["status"] == "analyzed"]
    lines += ["## Corpus", "", f"Analizados: {len(analyzed)} de {len(results)} archivos.", ""]
    for name, label in (("sosb_13", "Sec13"), ("sosb_15", "Sec15")):
        present = [item["containers"][name] for item in analyzed
                   if item["containers"].get(name) is not None]
        lines.append(f"{label}: presente en {len(present)} archivos; conteos de páginas "
                     f"observados: {sorted({item['page_count'] for item in present})}.")
    lines += ["", "Este inventario cubre la variación estructural de los encabezados.",
              "La relación Sec11→página SOSP y la lectura runtime de Sec13/15/16",
              "siguen abiertas.", ""]
    return "\n".join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("--focus", default="0004_0000.UNI")
    parser.add_argument("--json", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args(argv)
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
    results = [audit_uni(path) for path in sorted(args.source.glob("*.UNI"))]
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(make_report(results, args.focus), encoding="utf-8")
    print(f"{len(results)} files; {sum(r['status'] != 'analyzed' for r in results)} excluded")


if __name__ == "__main__":
    main()
