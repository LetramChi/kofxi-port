#!/usr/bin/env python3
"""Summarize read-only 02365C arena snapshots at allocation entry (32-byte units)."""
import argparse
import json
from pathlib import Path


def summarize_entry(event):
    arena, nodes = event["arena"], event["nodes"]
    addresses = [node[0] for node in nodes]
    valid = (event.get("supported") is True and bool(nodes)
             and event["cursor"] == addresses[0]
             and len(set(addresses)) == len(addresses)
             and event["stop"] == addresses[0]
             and arena in addresses)
    blocks = []
    for index, (address, next_address, units) in enumerate(nodes):
        valid &= next_address == addresses[(index + 1) % len(nodes)]
        valid &= 0x8C000000 <= address <= 0x8CFFFFF8 and address % 4 == 0
        if address == arena:
            valid &= units == 0
        else:
            valid &= units > 0 and address % 32 == 0 and address + units * 32 <= 0x8D000000
            blocks.append((address, units))
    ordered = sorted(blocks)
    valid &= all(a + units * 32 <= b for (a, units), (b, _) in zip(ordered, ordered[1:]))
    required = (event["bytes"] + 31) // 32 + 1
    total = sum(units for _, units in blocks)
    largest = max((units for _, units in blocks), default=0)
    return {"frame": event["frame"], "caller": event["caller"], "arena": arena,
            "requested_bytes": event["bytes"], "valid_list": bool(valid),
            "required_units": required, "free_blocks": len(blocks),
            "free_bytes_including_headers": total * 32,
            "largest_payload_bytes": max(0, (largest - 1) * 32),
            "classification": ("invalid_or_unsupported" if not valid else
                               "fits" if largest >= required else
                               "fragmented" if total >= required else "insufficient_total")}


def summarize(events):
    entries = [summarize_entry(event) for event in events if event["kind"] == "ram_alloc_entry"]
    return {"allocations": entries,
            "truncated": any(event["kind"] == "truncated" for event in events)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    args = parser.parse_args()
    events = [json.loads(line) for line in args.trace.read_text().splitlines() if line.strip()]
    print(json.dumps(summarize(events), indent=2))
