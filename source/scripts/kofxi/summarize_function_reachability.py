#!/usr/bin/env python3
"""Validate the headless reachability TSV and derive address/byte aggregates."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"
TSV = DOCS / "function_reachability.tsv"
MANIFEST = DOCS / "function_manifest.json"
lines = TSV.read_text().splitlines()
meta = {}
for line in lines:
    if not line.startswith("# "):
        break
    for cell in line[2:].split():
        key, value = cell.split("=", 1)
        meta[key] = value
columns = lines[2].split("\t")
rows = [dict(zip(columns, line.split("\t"))) for line in lines[3:] if line]
manifest = json.loads(MANIFEST.read_text())
by_address = {r["address"]: r for r in rows}
if len(by_address) != len(rows) or set(by_address) != set(manifest["functions"]):
    raise ValueError("reachability addresses differ from the manifest")
for address, row in by_address.items():
    if int(row["body_bytes"]) != manifest["functions"][address]["body_size_bytes"]:
        raise ValueError(f"body size mismatch at {address}")
summary = {}
for key in ("functions", "direct_functions", "address_taken_functions", "live_functions",
            "address_taken_only_functions", "not_reached_functions", "total_body_bytes",
            "direct_body_bytes", "live_body_bytes", "address_taken_only_body_bytes",
            "not_reached_body_bytes", "computed_call_sites"):
    summary[key] = int(meta[key])
summary["roots"] = [x.lower() for x in meta["root_addresses"].split(",") if x]
summary["results_tsv"] = "docs/decomp/kofxi/function_reachability.tsv"
summary["results_tsv_sha256"] = hashlib.sha256(TSV.read_bytes()).hexdigest()
summary["method"] = "Direct-call closure from roots; potential-live closure from roots plus all data-referenced function entries, then direct calls. Not runtime reachability."
summary["direct_body_percent"] = round(100 * summary["direct_body_bytes"] / summary["total_body_bytes"], 4)
summary["live_body_percent"] = round(100 * summary["live_body_bytes"] / summary["total_body_bytes"], 4)
summary["not_reached_body_percent"] = round(100 * summary["not_reached_body_bytes"] / summary["total_body_bytes"], 4)
(DOCS / "function_reachability_summary.json").write_text(json.dumps(summary, indent=2) + "\n")
print(json.dumps(summary, indent=2))
