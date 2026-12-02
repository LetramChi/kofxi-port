#!/usr/bin/env python3
"""Dump the three 0x8C0C6338 dispatch tables from captured R01 RAM.

The dispatcher reaches targets through:

* 0x8C12CA70[index]        (bit 0x0100 path, index from the caller stack)
* 0x8C12CAE8[index]        (low < 96 path)
* 0x8C12EC94[character] -> per-character table[index - 224]

This script reads those tables from a 16 MiB fixture snapshot, resolves the
per-character EC94 tables, and compares every target against the 40-address set
the dispatcher verifier knows. It does not execute the game and does not prove
which index a caller used.

Usage:
    python3 scripts/kofxi/dump_r01_dispatch_tables.py \
      artifacts/r01-fixtures-2026-11-10/*/uni-probe/call-8c0c6338-*.ram \
      --out docs/research/runtime/r01-dispatch-tables-2026-11-10.json
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import re
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
CA70 = 0x8C12CA70
CAE8 = 0x8C12CAE8
EC94 = 0x8C12EC94
CA70_COUNT = 256
CAE8_COUNT = 96
EC94_CHARACTERS = 64
EC94_ENTRIES = 32
KNOWN_RE = re.compile(r"CALLEE\((8c[0-9a-f]{6})\)")


def digest(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def known_targets(source: pathlib.Path) -> list[int]:
    text = source.read_text(encoding="utf-8")
    targets = {int(value, 16) for value in KNOWN_RE.findall(text)}
    targets.add(0x8C0C3B34)
    return sorted(targets)


def read32(ram: bytes, address: int) -> int:
    return struct.unpack_from("<I", ram, address & 0xFFFFFF)[0]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ram", type=pathlib.Path, nargs="+")
    parser.add_argument("--verifier-source", type=pathlib.Path,
                        default=ROOT / "recomp/tools/verify_uni_a029_0c6338_regs.cpp")
    parser.add_argument("--manifest", type=pathlib.Path,
                        default=ROOT / "docs/decomp/kofxi/function_manifest.json")
    parser.add_argument("--generated", type=pathlib.Path,
                        default=ROOT / "build/recomp-docker/games/kofxi/gen/kofxi.cpp")
    parser.add_argument("--out", type=pathlib.Path, required=True)
    args = parser.parse_args()

    known = known_targets(args.verifier_source)
    known_set = set(known)
    manifest = json.loads(args.manifest.read_text(encoding="utf-8"))["functions"]
    generated_ranges: dict[int, tuple[int, int]] = {}
    if args.generated.is_file():
        text = args.generated.read_text(encoding="utf-8")
        for match in re.finditer(r"// fn_([0-9a-f]{8}): guest 0x([0-9a-f]+)\.\.0x([0-9a-f]+)", text):
            generated_ranges[int(match.group(1), 16)] = (int(match.group(2), 16),
                                                         int(match.group(3), 16))
    report = {
        "scope": ("Static dump of the 0C6338 dispatch tables from captured RAM; "
                  "it does not execute or attribute a selector to an index."),
        "known_targets": [f"0x{value:08x}" for value in known],
        "tables": {"ca70": f"0x{CA70:08x}", "cae8": f"0x{CAE8:08x}",
                   "ec94": f"0x{EC94:08x}"},
        "generated_ranges": {f"0x{key:08x}": [f"0x{start:08x}", f"0x{end:08x}"]
                             for key, (start, end) in sorted(generated_ranges.items())},
        "runs": [],
    }

    for ram_path in args.ram:
        ram = ram_path.read_bytes()
        if len(ram) != 0x1000000:
            raise ValueError(f"{ram_path} is not 16 MiB")

        def target_state(value: int) -> dict:
            row = {"address": f"0x{value:08x}", "known": value in known_set}
            entry = manifest.get(f"0x{value:08x}")
            row["manifest_entry"] = entry is not None
            if entry is not None:
                row["canonical_name"] = entry.get("canonical_name")
                row["c_written"] = (entry.get("states") or {}).get("c_written")
                row["body_size_bytes"] = entry.get("body_size_bytes")
            if value in generated_ranges:
                start, end = generated_ranges[value]
                row["generated_range"] = [f"0x{start:08x}", f"0x{end:08x}"]
                row["generated_size_bytes"] = end - start
            return row

        ca70 = [read32(ram, CA70 + index * 4) for index in range(CA70_COUNT)]
        cae8 = [read32(ram, CAE8 + index * 4) for index in range(CAE8_COUNT)]
        ec94_rows = []
        ec94_targets = set()
        ec94_bases = set()
        for character in range(EC94_CHARACTERS):
            base = read32(ram, EC94 + character * 4)
            if not 0x8C000000 <= base < 0x8D000000:
                ec94_rows.append({"character": character, "base": f"0x{base:08x}",
                                  "entries": []})
                continue
            ec94_bases.add(base)
            entries = [read32(ram, base + index * 4) for index in range(EC94_ENTRIES)]
            ec94_targets.update(entries)
            ec94_rows.append({"character": character, "base": f"0x{base:08x}",
                              "entries": [f"0x{value:08x}" for value in entries]})

        all_targets = set(ca70) | set(cae8) | ec94_targets
        unknown = sorted(value for value in all_targets
                         if 0x8C000000 <= value < 0x8D000000 and value not in known_set)
        zero = sorted(value for value in all_targets if value == 0)
        outside = sorted(value for value in all_targets
                         if value and not 0x8C000000 <= value < 0x8D000000)
        table_bytes = b"".join(struct.pack("<I", value) for value in ca70 + cae8)
        for row in ec94_rows:
            for value in row["entries"]:
                table_bytes += struct.pack("<I", int(value, 16))
        run = {
            "ram": str(ram_path),
            "ram_sha256": digest(ram_path),
            "tables_sha256": hashlib.sha256(table_bytes).hexdigest(),
            "ec94_bases": [f"0x{value:08x}" for value in sorted(ec94_bases)],
            "unique_targets": [f"0x{value:08x}" for value in sorted(all_targets)],
            "unique_in_known_set": len([value for value in all_targets if value in known_set]),
            "unknown_targets": [f"0x{value:08x}" for value in unknown],
            "unknown_details": [target_state(value) for value in unknown],
            "known_targets_not_in_tables": [f"0x{value:08x}" for value in known
                                            if value not in all_targets],
            "manifest_missing_targets": [f"0x{value:08x}" for value in sorted(all_targets)
                                         if 0x8C000000 <= value < 0x8D000000
                                         and f"0x{value:08x}" not in manifest],
            "manifest_size_mismatches": [
                {"address": f"0x{value:08x}",
                 "manifest": manifest[f"0x{value:08x}"].get("body_size_bytes"),
                 "generated": generated_ranges[value][1] - generated_ranges[value][0]}
                for value in sorted(all_targets)
                if f"0x{value:08x}" in manifest and value in generated_ranges
                and manifest[f"0x{value:08x}"].get("body_size_bytes") is not None
                and manifest[f"0x{value:08x}"]["body_size_bytes"] != generated_ranges[value][1] - generated_ranges[value][0]
            ],
            "zero_entries": len(zero),
            "outside_ram_targets": [f"0x{value:08x}" for value in outside],
        }
        if "reference_tables" not in report:
            report["reference_tables"] = {
                "ram": str(ram_path),
                "ca70": [f"0x{value:08x}" for value in ca70],
                "cae8": [f"0x{value:08x}" for value in cae8],
                "ec94": ec94_rows,
            }
        report["runs"].append(run)
        print(f"{ram_path.name}: unique={len(all_targets)} known={run['unique_in_known_set']} "
              f"unknown={len(unknown)} zero={len(zero)}")
        for value in unknown:
            print(f"  unknown 0x{value:08x}")

    if len(report["runs"]) > 1:
        report["same_target_union"] = all(
            set(run["unique_targets"]) == set(report["runs"][0]["unique_targets"])
            for run in report["runs"])
        report["same_tables"] = all(
            run["tables_sha256"] == report["runs"][0]["tables_sha256"]
            for run in report["runs"])
        report["same_ec94_bases"] = all(
            run["ec94_bases"] == report["runs"][0]["ec94_bases"]
            for run in report["runs"])

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
