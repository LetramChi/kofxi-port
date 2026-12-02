#!/usr/bin/env python3
"""Compare the four repeated Sec2 blocks across a UNI corpus.

The result is structural evidence only; field names are intentionally absent.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path
import sys
from collections import Counter

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

BLOCKS = ((0, 8, 104), (1, 104, 200), (2, 200, 216), (3, 216, 256))


def analyze(root: Path) -> dict:
    rows = []
    excluded = []
    samples = []
    for path in sorted(root.rglob("*.UNI")):
        raw = path.read_bytes()
        try:
            sec = UNIFile.parse(raw).sections.get(2)
        except (ValueError, struct.error) as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        if sec is None:
            excluded.append({"file": path.name, "reason": "missing Sec2"})
            continue
        if len(sec.data) != 256 or struct.unpack_from('<4H', sec.data) != (8, 104, 200, 216):
            excluded.append({"file": path.name, "reason": "unsupported Sec2 boundaries/size",
                             "size": len(sec.data)})
            continue
        samples.append(sec.data)
        blocks = []
        for index, start, end in BLOCKS:
            data = sec.data[start:end]
            words = list(struct.unpack(f"<{len(data)//2}H", data))
            blocks.append({"index": index, "offset": start, "size": len(data),
                           "sha1": hashlib.sha1(data).hexdigest(),
                           "u16_min": min(words), "u16_max": max(words),
                           "nonzero": sum(v != 0 for v in words)})
        rows.append({"file": path.relative_to(root).as_posix(),
                     "sha256": hashlib.sha256(raw).hexdigest(),
                     "size": len(sec.data), "blocks": blocks,
                     "u16": list(struct.unpack('<128H', sec.data))})
    summary = []
    for index, start, end in BLOCKS:
        hashes = {row["blocks"][index]["sha1"] for row in rows}
        summary.append({"index": index, "offset": start, "size": end - start,
                        "files": len(rows), "distinct_hashes": len(hashes),
                        "constant": len(hashes) == 1})
    fields = []
    for block, start, end in BLOCKS:
        for offset in range(start, end, 2):
            counts = Counter(struct.unpack_from('<H', data, offset)[0] for data in samples)
            signed = [v if v < 32768 else v - 65536 for v in counts]
            fields.append({"block": block, "offset": offset,
                           "distinct": len(counts), "constant": len(counts) == 1,
                           "s16_min": min(signed) if signed else None,
                           "s16_max": max(signed) if signed else None,
                           "values": dict(sorted(counts.items()))})
    return {"files": len(rows), "blocks": summary, "rows": rows,
            "excluded": excluded, "fields": fields,
            "caveat": "Boundaries are the observed Sec2 layout, not semantic field boundaries."}


def markdown(report: dict) -> str:
    out = ["# Experimento offline de Sec2", "",
           "Comparación byte a byte de las cuatro fronteras observadas en Sec2.",
           "No asigna nombres físicos a campos.", "", "| Bloque | Offset | Bytes | Hashes distintos | Constante |",
           "|---:|---:|---:|---:|---|"]
    for row in report["blocks"]:
        out.append(f"| {row['index']} | `0x{row['offset']:02X}` | {row['size']} | {row['distinct_hashes']} | {'sí' if row['constant'] else 'no'} |")
    out += ["", f"Archivos comparables: **{report['files']}**.", "",
            f"Excluidos: **{len(report['excluded'])}**. Campos u16 de payload: **{len(report['fields'])}**; constantes: **{sum(f['constant'] for f in report['fields'])}**.", "",
            "## Comparación por campo", "",
            "Offsets relativos a Sec2. s16 es una interpretación experimental del mismo word.", "",
            "| Offset | Bloque | Valores distintos | Mín s16 | Máx s16 |",
            "|---:|---:|---:|---:|---:|"]
    for f in report['fields']:
        out.append(f"| `0x{f['offset']:02X}` | {f['block']} | {f['distinct']} | {f['s16_min']} | {f['s16_max']} |")
    out += ["", "## Exclusiones", ""]
    out += [f"- `{r['file']}`: {r['reason']}" for r in report['excluded']]
    out += ["",
            "## Próximo experimento", "",
            "Cruzar los campos variables con registros de acciones y estados del webapp; sólo etiquetar un campo como física cuando exista una correlación repetible y un consumidor SH-4 compatible.", ""]
    return "\n".join(out)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path)
    ap.add_argument("--json", type=Path)
    ap.add_argument("--report", type=Path)
    args = ap.parse_args()
    result = analyze(args.root)
    if args.json:
        args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    if args.report:
        args.report.write_text(markdown(result), encoding="utf-8")
    if not args.json and not args.report:
        print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
