#!/usr/bin/env python3
"""Inventory the bounded u16 payload shape of UNI Section 20."""
from __future__ import annotations

import argparse
import json
from collections import Counter
from pathlib import Path
import struct
import sys


def parse_sec20(data: bytes) -> dict | None:
    if len(data) < 0x10 or struct.unpack_from("<H", data, 0)[0] != 0x10:
        return None
    base = 0x10
    if (len(data) - base) % 2:
        return None
    values = list(struct.unpack_from("<" + "H" * ((len(data) - base) // 2),
                                     data, base))
    signed = [value - 0x10000 if value & 0x8000 else value
              for value in values]
    non_padding = [value for value in values if value != 0xFFFF]
    return {
        "size": len(data),
        "base": base,
        "u16_count": len(values),
        "padding_ff_count": len(values) - len(non_padding),
        "non_padding_count": len(non_padding),
        "raw_values": values,
        "signed_min": min(signed) if signed else None,
        "signed_max": max(signed) if signed else None,
        "header_prefix": data[:base].hex(),
    }


def audit(path: Path) -> dict:
    from pal_uni_parser import UNIFile
    uni = UNIFile.parse(path.read_bytes())
    section = uni.sections.get(20)
    if section is None:
        return {"file": path.name, "status": "missing"}
    parsed = parse_sec20(section.data)
    return {"file": path.name,
            "status": "analyzed" if parsed is not None else "invalid",
            "summary": parsed}


def report(results: list[dict], focus: str) -> str:
    selected = next((item for item in results if item["file"] == focus), None)
    lines = ["# Auditoría estructural de Sec20", "",
             "Sec20 se reporta como una secuencia acotada de palabras `u16` "
             "desde el offset interno `0x10`. Los valores se conservan como "
             "bytes; la vista signed solo describe su rango y no asigna semántica.", ""]
    if selected and selected["status"] == "analyzed":
        s = selected["summary"]
        lines += [f"## {focus}", "",
                  f"Tamaño: {s['size']} bytes; palabras desde `0x10`: "
                  f"{s['u16_count']}; `0xFFFF` de relleno: "
                  f"{s['padding_ff_count']}; palabras no vacías: "
                  f"{s['non_padding_count']}; rango signed observado: "
                  f"{s['signed_min']}..{s['signed_max']}.", "",
                  f"Prefijo: `{s['header_prefix']}`", ""]
    analyzed = [item for item in results if item["status"] == "analyzed"]
    lines += ["## Corpus", "",
              f"Analizados: {len(analyzed)} de {len(results)} archivos.", "",
              "Las variantes de tamaño y los prefijos distintos quedan "
              "registrados para buscar lectores runtime; todavía no se asigna "
              "a Sec20 una función de gameplay.", ""]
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
