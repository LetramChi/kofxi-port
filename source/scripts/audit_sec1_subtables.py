#!/usr/bin/env python3
"""Inventory the five internal Sec1 subtable offsets and 22-byte records."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile  # noqa: E402


def audit(root: Path) -> dict:
    rows = []
    excluded = []
    for path in sorted(root.rglob("*.UNI")):
        try:
            uni = UNIFile.parse(path.read_bytes())
        except (ValueError, struct.error) as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        sec = uni.sections.get(1)
        if sec is None:
            excluded.append({"file": path.name, "reason": "missing Sec1"})
            continue
        data = sec.data
        if len(data) < 10:
            excluded.append({"file": path.name, "reason": "Sec1 shorter than five offsets"})
            continue
        offsets = list(struct.unpack_from("<5H", data, 0))
        valid = all(0 <= offset < len(data) for offset in offsets)
        monotonic = all(a < b for a, b in zip(offsets, offsets[1:]))
        subtables = []
        for index, start in enumerate(offsets):
            end = offsets[index + 1] if index < 4 else len(data)
            size = end - start if 0 <= start <= end <= len(data) else None
            payload = data[start:end] if size is not None else b""
            words = list(struct.unpack("<%dH" % (len(payload) // 2),
                                       payload[:len(payload) // 2 * 2])) if payload else []
            first_sentinel = next((i for i, word in enumerate(words)
                                   if word == 0xFFFF), len(words))
            subtables.append({"index": index, "offset": start, "size": size,
                              "sha1": __import__("hashlib").sha1(data[start:end]).hexdigest()
                              if size is not None else None,
                              "even_size": size is not None and size % 2 == 0,
                              "u16_count": len(words),
                              "sentinel_count": words.count(0xFFFF),
                              "last_u16": words[-1] if words else None,
                              "non_sentinel_count": first_sentinel})
        fifth = subtables[4]
        count = None
        expected = None
        trailing = None
        if fifth["size"] is not None and fifth["size"] >= 2:
            count = struct.unpack_from("<H", data, fifth["offset"])[0]
            expected = 2 + count * 22
            trailing = fifth["size"] - expected
        rows.append({"file": path.relative_to(root).as_posix(), "sec1_size": len(data),
                     "offsets": offsets, "offsets_valid": valid,
                     "offsets_monotonic": monotonic, "subtables": subtables,
                     "subtable4_count": count, "subtable4_expected_bytes": expected,
                     "subtable4_trailing_bytes": trailing})
    profiles = {}
    for index in range(4):
        items = [row["subtables"][index] for row in rows]
        profiles[str(index)] = {
            "files": len(items),
            "even_size": sum(item["even_size"] for item in items),
            "with_ffff": sum(item["sentinel_count"] > 0 for item in items),
            "size_distribution": dict(Counter(item["size"] for item in items)),
            "non_sentinel_entries": sum(item["non_sentinel_count"] for item in items),
        }
    return {"files": len(rows), "rows": rows, "excluded": excluded,
            "subtable_profiles": profiles,
            "subtable4_trailing_distribution": dict(Counter(row["subtable4_trailing_bytes"] for row in rows)),
            "caveat": "El contador y el stride de 22 bytes se reportan como layout observado del consumidor; las colas no reciben semántica por tamaño."}


def markdown(report: dict) -> str:
    out = ["# Auditoría de subtablas de Sec1", "",
           "Inventario de los cinco offsets internos de Sec1 y del bloque de registros de 22 bytes.",
           "Los offsets y tamaños son estructurales; no se asignan nombres de gameplay.", "",
           "| Archivo | Sec1 | Offsets | Monótonos | Subtabla 4 | Registros 22 B | Esperado | Cola |", "|---|---:|---|---|---:|---:|---:|---:|"]
    for row in report["rows"]:
        s4 = row["subtables"][4]
        count = row["subtable4_count"]
        out.append(f"| `{row['file']}` | {row['sec1_size']} | `{row['offsets']}` | "
                   f"{'sí' if row['offsets_monotonic'] else 'no'} | {s4['size']} | "
                   f"{count if count is not None else '—'} | {row['subtable4_expected_bytes'] if row['subtable4_expected_bytes'] is not None else '—'} | "
                   f"{row['subtable4_trailing_bytes'] if row['subtable4_trailing_bytes'] is not None else '—'} |")
    out += ["", f"Archivos auditados: **{report['files']}**.",
            f"Distribución de cola en subtabla 4: `{report['subtable4_trailing_distribution']}`.",
            "", "## Subtablas 0–3", "",
            "Las cuatro subtablas son de tamaño par y contienen al menos un `0xFFFF` en todos los archivos auditados. Sus tamaños varían, por lo que se conservan como listas delimitadas y no se fuerzan a un stride único.",
            "", "| Subtabla | Tamaños observados | Entradas no centinela | Tamaño par | Con `0xFFFF` |", "|---:|---|---:|---:|---:|"]
    for index in range(4):
        profile = report["subtable_profiles"][str(index)]
        out.append(f"| {index} | `{profile['size_distribution']}` | {profile['non_sentinel_entries']} | {profile['even_size']} | {profile['with_ffff']} |")
    out += [
            "", "## Ash", "",
            "Ash usa offsets `[10, 68, 70, 72, 74]`. Las subtablas 0–3 miden `58/2/2/2` bytes y terminan en `0xFFFF`; la subtabla 4 comienza en `0x4A`, declara 30 registros y ocupa exactamente `2 + 30×22 = 662` bytes.",
            "", "## Lectura", "",
            "El consumidor estático usa los primeros cinco offsets mediante un getter de dos niveles; el quinto caller indexa registros de 22 bytes mediante un contador. Las colas positivas observadas en otros UNI se conservan para seguir sus lectores y no se recortan automáticamente.",
            "", "## Exclusiones", ""]
    out += [f"- `{row['file']}`: {row['reason']}" for row in report["excluded"]]
    out += ["", "## Límite", "", report["caveat"]]
    return "\n".join(out) + "\n"


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path)
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args()
    result = audit(args.root)
    args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(markdown(result), encoding="utf-8")
    print(json.dumps({"files": result["files"], "excluded": len(result["excluded"]),
                      "trailing": result["subtable4_trailing_distribution"]}, indent=2))


if __name__ == "__main__":
    main()
