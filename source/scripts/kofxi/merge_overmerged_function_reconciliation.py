#!/usr/bin/env python3
"""Mark seven ASM-backed boundaries recovered by splitting two overmerged bodies."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"
CENSUS = DOCS / "function_boundary_reconciliation.tsv"
SPLIT = DOCS / "overmerged_function_reconciliation.tsv"
rows = {}
for line in CENSUS.read_text().splitlines():
    if line and not line.startswith("#"):
        address, name, category, size = line.split("\t")
        rows[address.lower()] = [address, name, category, size]
split = {}
for line in SPLIT.read_text().splitlines():
    if not line or line.startswith("#"):
        continue
    address, name, size = line.split("\t")
    split[address.lower()] = (name, size)
for key in ("0x8c056bc8", "0x8c056ce6", "0x8c057210", "0x8c057330", "0x8c057438", "0x8c0d6016", "0x8c0d60c0"):
    if key not in rows or rows[key][2] != "inside_fresh_function" or key not in split:
        raise ValueError(f"unexpected overmerged boundary: {key}")
    rows[key] = [rows[key][0], split[key][0], "split_overmerged_boundary", split[key][1]]
CENSUS.write_text("# address\tannotated_name\tclassification\tbody_bytes\n" +
    "\n".join("\t".join(rows[k]) for k in sorted(rows, key=lambda x: int(x, 16))) + "\n")
print(f"reconciled {len(split)} split bodies and seven formerly interior starts")
