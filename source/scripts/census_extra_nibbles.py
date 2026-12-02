#!/usr/bin/env python3
"""Censo de los nibbles bajos de los handlers de Sec10 en el corpus.

El nibble bajo de `xflags` elige el handler del «extra» de cada registro (y el
nibble alto, sus 4 bits altos). El recuento dice qué handlers existen de
verdad en los ficheros y, por tanto, dónde queda trabajo de semántica.

Uso:
    python3 scripts/census_extra_nibbles.py fs_extracted
    python3 scripts/census_extra_nibbles.py fs_extracted --json /tmp/census.json
"""
from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402

LOW_NIBBLE_WIDTH = (0, 0, 2, 2, 4, 2, 4, 2, 2, 2, 4, 6, 0, 0, 2, 4)


def census(source: Path) -> dict:
    uses: Counter = Counter()
    characters: dict[int, set[str]] = {n: set() for n in range(16)}
    pairs: Counter = Counter()
    files = 0
    records = 0
    for path in sorted(source.glob("*.UNI")):
        files += 1
        uni = UNIFile.parse(path.read_bytes())
        for anim in parse_animation_table(uni.sections[10].data):
            for record in anim.records:
                records += 1
                high = (record.xflags >> 4) & 0xF
                low = record.xflags & 0xF
                pairs[(high, low)] += 1
                for nibble in (high, low):
                    if nibble:
                        uses[nibble] += 1
                        characters[nibble].add(path.name)
    return {
        "files": files,
        "records": records,
        "nibbles": [
            {"nibble": n, "records": uses[n], "characters": len(characters[n]),
             "width": LOW_NIBBLE_WIDTH[n]}
            for n in range(16)
        ],
        "pairs": [{"high": h, "low": l, "records": c}
                  for (h, l), c in pairs.most_common()],
    }


def report(result: dict) -> str:
    lines = [f"ficheros: {result['files']}  registros: {result['records']}", "",
             "| nibble | registros | personajes | ancho |",
             "|---:|---:|---:|---:|"]
    for row in result["nibbles"]:
        lines.append(f"| {row['nibble']:X} | {row['records']} | {row['characters']} | "
                     f"{row['width']} |")
    lines += ["", "combinaciones mas frecuentes:",
              "| alto:bajo | registros |", "|---|---:|"]
    for row in result["pairs"][:12]:
        lines.append(f"| {row['high']:X}:{row['low']:X} | {row['records']} |")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, nargs="?", default=ROOT / "fs_extracted")
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    result = census(args.source)
    print(report(result))
    if args.json:
        args.json.write_text(json.dumps(result, indent=2) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
