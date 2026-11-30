#!/usr/bin/env python3
"""List manifest function addresses absent from both Ghidra censuses."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"


def main():
    manifest = json.loads((DOCS / "function_manifest.json").read_text())
    ghidra = {row["addr"].lower(): row.get("name") or ""
              for row in json.loads((DOCS / "ghidra_symbols.json").read_text())["functions"]}
    auto = {line.split("\t", 1)[0].lower()
            for line in (DOCS / "headless_functions.tsv").read_text().splitlines()
            if line and not line.startswith("#")}
    rows = [(address, function.get("canonical_name") or "")
            for address, function in manifest["functions"].items()
            if address not in ghidra and address not in auto]
    Path("/tmp/kofxi-c-only-function-starts.tsv").write_text(
        "".join(f"{address}\t{name}\n" for address, name in rows))
    print(f"{len(rows)} tracked C starts absent from both Ghidra lists")


if __name__ == "__main__":
    main()
