#!/usr/bin/env python3
"""Summarize normalized Section 10 extras by candidate family.

The report deliberately keeps xflags, length and exact payload hash separate:
an xflags value is not assumed to be a format identifier.
"""
from __future__ import annotations

import argparse
import collections
import json
from pathlib import Path


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("inventory", type=Path)
    ap.add_argument("--output", type=Path)
    ap.add_argument("--top", type=int, default=12)
    ap.add_argument("--max-families", type=int,
                    help="limitar la tabla principal a las familias más frecuentes")
    args = ap.parse_args()

    rows = json.loads(args.inventory.read_text(encoding="utf-8"))
    by_flag: dict[int, list[dict]] = collections.defaultdict(list)
    for row in rows:
        by_flag[row["xflags"]].append(row)

    out: list[str] = [
        "# Familias de extras de Section 10",
        "",
        "Inventario generado desde `inventory_uni_extras.py`. Un grupo exacto",
        "usa `xflags + longitud + SHA-256`; esto evita tratar `xflags` como",
        "un identificador de formato único.",
        "",
        f"- Registros: {len(rows):,}",
        f"- `xflags` distintos: {len(by_flag):,}",
        "",
        "## Resumen por xflags",
        "",
        "| xflags | registros | personajes | longitudes principales | hashes exactos |",
        "|---:|---:|---:|---|---:|",
    ]
    family_order = sorted(by_flag.items(), key=lambda item: (-len(item[1]), item[0]))
    if args.max_families is not None:
        family_order = family_order[:args.max_families]
    for flag, group in family_order:
        lengths = collections.Counter(r["extra_len"] for r in group)
        hashes = {r["sha256"] for r in group}
        files = {r["file"] for r in group}
        length_text = ", ".join(f"{n}B ({c})" for n, c in lengths.most_common(5))
        out.append(f"| `0x{flag:04x}` | {len(group):,} | {len(files)} | {length_text} | {len(hashes):,} |")

    out += ["", "## Patrones exactos más compartidos", "", "| xflags | longitud | usos | personajes | payload |", "|---:|---:|---:|---:|---|"]
    exact = collections.defaultdict(list)
    for row in rows:
        exact[(row["xflags"], row["extra_len"], row["sha256"])].append(row)
    for (flag, length, _hash), group in sorted(exact.items(), key=lambda item: -len(item[1]))[:args.top]:
        files = len({r["file"] for r in group})
        out.append(f"| `0x{flag:04x}` | {length} | {len(group):,} | {files} | `{group[0]['extra_hex']}` |")

    out += ["", "## Patrones restringidos a un personaje", "", "Estos son candidatos de payload específico, no pruebas de semántica.", "", "| xflags | longitud | personaje | anim | seq | payload |", "|---:|---:|---|---:|---:|---|"]
    restricted = []
    for key, group in exact.items():
        files = {r["file"] for r in group}
        if len(files) == 1:
            row = group[0]
            restricted.append((len(group), row))
    for _count, row in sorted(restricted, key=lambda item: (item[1]["xflags"], item[1]["extra_len"], item[1]["file"], item[1]["anim_id"]))[:args.top]:
        out.append(f"| `0x{row['xflags']:04x}` | {row['extra_len']} | {row['file']} | {row['anim_id']} | {row['seq']} | `{row['extra_hex']}` |")

    text = "\n".join(out) + "\n"
    if args.output:
        args.output.write_text(text, encoding="utf-8")
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
