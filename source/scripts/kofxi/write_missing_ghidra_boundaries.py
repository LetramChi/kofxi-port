#!/usr/bin/env python3
"""Write versioned Ghidra starts absent from the fresh headless census."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"


def main():
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("/tmp/kofxi-missing-ghidra-boundaries.tsv")
    annotations = json.loads((DOCS / "ghidra_symbols.json").read_text())["functions"]
    fresh = {line.split("\t", 1)[0].lower()
             for line in (DOCS / "headless_functions.tsv").read_text().splitlines()
             if line and not line.startswith("#")}
    missing = [row for row in annotations if row["addr"].lower() not in fresh]
    output.write_text("".join(f"{row['addr']}\t{row.get('name') or ''}\n" for row in missing))
    print(f"{len(missing)} annotated starts absent from fresh headless function entries")


if __name__ == "__main__":
    main()
