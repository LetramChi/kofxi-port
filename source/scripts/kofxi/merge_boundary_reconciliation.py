#!/usr/bin/env python3
"""Merge forced Ghidra decode results into the annotated-boundary census."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"


def main():
    census_path = DOCS / "function_boundary_reconciliation.tsv"
    decoded_path = Path("/tmp/kofxi-asm-boundary-probe.tsv")
    census = {}
    for line in census_path.read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        address, name, category, size = line.split("\t")
        census[address.lower()] = [address, name, category, size]
    for line in decoded_path.read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        address, name, category, size = line.split("\t")
        key = address.lower()
        if key not in census or census[key][2] != "not_instruction":
            raise ValueError(f"unexpected forced-decode address: {address}")
        census[key] = [address, name, category, size]
    rows = ["# address\tannotated_name\tclassification\tbody_bytes"]
    rows.extend("\t".join(census[address])
                for address in sorted(census, key=lambda value: int(value, 16)))
    census_path.write_text("\n".join(rows) + "\n")
    print(f"reconciled {len(census)} annotated starts")


if __name__ == "__main__":
    main()
