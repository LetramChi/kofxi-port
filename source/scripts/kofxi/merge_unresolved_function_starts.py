#!/usr/bin/env python3
"""Record Ghidra-decoded annotated starts missing from the versioned ASM export."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CENSUS = ROOT / "docs/decomp/kofxi/function_boundary_reconciliation.tsv"
PROBE = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("/tmp/kofxi-unresolved-starts-probe.tsv")

rows = {}
for line in CENSUS.read_text().splitlines():
    if line and not line.startswith("#"):
        address, name, category, size = line.split("\t")
        rows[address.lower()] = [address, name, category, size]
for line in PROBE.read_text().splitlines():
    if not line or line.startswith("#"):
        continue
    address, name, category, size = line.split("\t")
    key = address.lower()
    if category != "decoded_annotated_start" or not size or key not in rows or rows[key][2] != "not_instruction":
        raise ValueError(f"unexpected decoded boundary: {line}")
    rows[key] = [address, name, "decoded_unbacked_annotation_start", size]
CENSUS.write_text("# address\tannotated_name\tclassification\tbody_bytes\n" +
    "\n".join("\t".join(rows[k]) for k in sorted(rows, key=lambda x: int(x, 16))) + "\n")
print(f"reconciled {len(rows)} annotated starts; decoded {sum(r[2] == 'decoded_unbacked_annotation_start' for r in rows.values())} unbacked starts")
