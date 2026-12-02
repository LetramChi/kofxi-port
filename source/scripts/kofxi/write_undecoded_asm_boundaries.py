#!/usr/bin/env python3
"""Select old function annotations lacking code units but backed by ASM exports."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"
ASM = ROOT / "decomp/_ghidra_export/kofxi"


def main():
    functions = json.loads((DOCS / "ghidra_symbols.json").read_text())["functions"]
    classes = {}
    for line in (DOCS / "function_boundary_reconciliation.tsv").read_text().splitlines():
        if line and not line.startswith("#"):
            address, _, category, _ = line.split("\t")
            classes[address.lower()] = category
    candidates = []
    for function in functions:
        address = function["addr"]
        if classes.get(address.lower()) != "not_instruction":
            continue
        prefix = address[2:].upper()
        if any(ASM.glob(prefix + "_*.asm")):
            candidates.append(function)
    path = Path("/tmp/kofxi-undecoded-asm-boundaries.tsv")
    path.write_text("".join(f"{row['addr']}\t{row.get('name') or ''}\n" for row in candidates))
    print(f"{len(candidates)} undecoded annotated starts have versioned ASM exports")


if __name__ == "__main__":
    main()
