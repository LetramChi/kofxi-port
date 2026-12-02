#!/usr/bin/env python3
"""Collapse a raw Flycast BIOS MMIO JSONL trace into a reviewable fixture.

Consecutive identical accesses are represented by one record with ``count``.
The comparison key deliberately excludes the SH-4 PC and repetition count:
the portable C has no guest PC, and polling duration depends on emulator timing.
Operation, width, address, value, and their transition order remain exact.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
from typing import Any, Iterator


FORMAT = "atomiswave-bios-mmio-rle-v1"
SPG_STATUS = "0xA05F810C"


def records(path: Path) -> Iterator[dict[str, Any]]:
    with path.open(encoding="utf-8") as source:
        for line_number, line in enumerate(source, 1):
            if not line.strip():
                continue
            record = json.loads(line)
            missing = {"seq", "pc_phys", "op", "width", "addr", "value"} - record.keys()
            if missing:
                names = ", ".join(sorted(missing))
                raise ValueError(f"{path}:{line_number}: missing fields: {names}")
            yield record


def access_key(record: dict[str, Any]) -> tuple[Any, ...]:
    return record["op"], record["width"], record["addr"], record["value"]


def canonicalize(record: dict[str, Any]) -> dict[str, Any]:
    record = dict(record)
    # SPG_STATUS also contains the live scanline and horizontal blank flags.
    # gfx_wait_vsync_n observes only bit 13, so preserve that semantic value.
    if record["op"] == "R" and record["addr"] == SPG_STATUS:
        record["value"] = f"0x{int(record['value'], 16) & 0x2000:08X}"
    return record


def collapse(path: Path) -> tuple[list[dict[str, Any]], int, int]:
    output: list[dict[str, Any]] = []
    input_count = 0
    last_raw_seq = -1
    for source_record in records(path):
        input_count += 1
        last_raw_seq = int(source_record["seq"])
        record = canonicalize(source_record)
        key = access_key(record)
        if output and access_key(output[-1]) == key:
            output[-1]["count"] += 1
            output[-1]["seq_end"] = record["seq"]
            continue
        output.append({
            "op": record["op"],
            "width": record["width"],
            "addr": record["addr"],
            "value": record["value"],
            "pc_phys": record["pc_phys"],
            "seq_start": record["seq"],
            "seq_end": record["seq"],
            "count": 1,
        })
    return output, input_count, last_raw_seq


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="raw JSONL emitted by Flycast")
    parser.add_argument("output", type=Path, help="normalized JSONL fixture")
    args = parser.parse_args()

    raw = args.input.read_bytes()
    collapsed, input_count, last_raw_seq = collapse(args.input)
    metadata = {
        "format": FORMAT,
        "raw_sha256": hashlib.sha256(raw).hexdigest(),
        "input_record_count": input_count,
        "last_raw_seq": last_raw_seq,
        "transition_count": len(collapsed),
        "comparison_key": ["op", "width", "addr", "value"],
        "count_policy": "diagnostic_only_poll_timing_varies",
    }

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", encoding="utf-8") as destination:
        destination.write(json.dumps(metadata, sort_keys=True, separators=(",", ":")) + "\n")
        for record in collapsed:
            destination.write(json.dumps(record, sort_keys=True, separators=(",", ":")) + "\n")

    print(f"{input_count} input records -> {len(collapsed)} transitions: {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
