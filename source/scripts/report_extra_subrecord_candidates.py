#!/usr/bin/env python3
"""Reporta candidatos a subregistros de 6 bytes dentro de ``r.extra``.

Esto es un inventario heurístico, no un decodificador: sólo considera offsets
pares y una forma conservadora (boxID 0x20..0x3f, y/mitades plausibles). No
modifica la extracción ni convierte los resultados en hitboxes del webapp.
"""
from __future__ import annotations

import argparse
import collections
import json
from pathlib import Path


def candidates(row: dict, exact_len: int | None = None) -> list[dict]:
    if exact_len is not None and row["extra_len"] != exact_len:
        return []
    raw = bytes.fromhex(row["extra_hex"])
    out = []
    for rel in range(0, len(raw) - 5, 2):
        block = raw[rel:rel + 6]
        if not (0x20 <= block[1] <= 0x3F and block[2] <= 0x7F
                and block[4] <= 0x80 and block[5] <= 0x80):
            continue
        out.append({
            "file": row["file"], "anim_id": row["anim_id"],
            "seq": row["seq"], "xflags": row["xflags"],
            "extra_len": row["extra_len"], "offset_rel": rel,
            "offset": row["extra_offset"] + rel,
            "raw_hex": block.hex(" "),
        })
    return out


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("inventory", type=Path)
    ap.add_argument("--output", type=Path)
    ap.add_argument("--exact-len", type=int,
                    help="limita el inventario a payloads de esta longitud")
    args = ap.parse_args()
    rows = json.loads(args.inventory.read_text(encoding="utf-8"))
    found = [c for row in rows if row.get("extra_hex") and row.get("extra_offset")
             for c in candidates(row, args.exact_len)]
    by_family = collections.Counter((r["xflags"], r["extra_len"]) for r in found)
    by_file = collections.Counter(r["file"] for r in found)
    out = ["# Candidatos a subregistros de 6 bytes", "",
           "> Inventario heurístico; no implica semántica runtime.", "",
           f"Candidatos: **{len(found):,}**", "",
           "## Familias (`xflags`, longitud)", "",
           "| xflags | longitud | candidatos |", "|---:|---:|---:|"]
    for (xf, length), n in by_family.most_common():
        out.append(f"| `0x{xf:04x}` | {length} | {n:,} |")
    out += ["", "## Ejemplos", "",
            "| archivo | anim | seq | xflags | rel | bytes |",
            "|---|---:|---:|---:|---:|---|"]
    for r in sorted(found, key=lambda x: (x["file"], x["anim_id"], x["seq"], x["offset_rel"]))[:300]:
        out.append(f"| {r['file']} | {r['anim_id']} | {r['seq']} | "
                   f"`0x{r['xflags']:04x}` | `0x{r['offset_rel']:x}` | `{r['raw_hex']}` |")
    out += ["", "## Cobertura", "",
            f"Archivos con candidatos: **{len(by_file)}**.", "",
            "La posición relativa y el bloque circundante deben validarse antes "
            "de añadir una regla al parser o al webapp."]
    text = "\n".join(out) + "\n"
    if args.output:
        args.output.write_text(text, encoding="utf-8")
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
