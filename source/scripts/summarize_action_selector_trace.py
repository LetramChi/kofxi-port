#!/usr/bin/env python3
"""Summarize a KOF XI action-selector trace.

The versus probe writes ``action_selector_entry`` and
``action_candidate_result`` events when ``KOFXI_UNI_ACTION_SELECTOR_TRACE`` is
set.  The selector ``0x8C0A4410`` walks a candidate table and stops at the
first candidate whose return is not ``-1`` (``0xFFFF`` as u16).  This script
turns that stream into ``candidate index -> action`` pairs and cross-checks the
action against the per-frame sampler.

It is a diagnostic summary, not a proof of natural input: the scenario still
comes from the host script and the probe is opt-in instrumentation.
"""
from __future__ import annotations

import argparse
import collections
import json
from pathlib import Path


def read_events(path: Path):
    for line in path.open():
        try:
            yield json.loads(line)
        except json.JSONDecodeError:
            continue


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--events", type=Path, required=True,
                    help="uni-probe/events.ndjson")
    ap.add_argument("--samples", type=Path,
                    help="main events.ndjson with the per-frame sampler")
    ap.add_argument("--json", type=Path)
    args = ap.parse_args()

    entries = {}
    results = collections.defaultdict(list)
    for event in read_events(args.events):
        kind = event.get("kind")
        if kind == "action_selector_entry":
            entries[(event["frame"], event["actor"])] = event
        elif kind == "action_candidate_result":
            results[(event["frame"], event["actor"])].append(
                (event["stored_index"], event["status"]))

    selected = {}
    for key, rows in results.items():
        for index, status in rows:
            if status != 0xFFFF:
                selected[key] = (index, status)
                break

    # object id -> action per frame, from the sampler
    sampled = {}
    if args.samples:
        for event in read_events(args.samples):
            if event.get("kind") != "sample":
                continue
            frame = event.get("frame")
            for player in event.get("players", []):
                sampled[(frame, player.get("object"))] = player.get("actionID")

    counts = collections.Counter(selected.values())
    rows = []
    for (frame, actor), (index, status) in sorted(selected.items()):
        entry = entries.get((frame, actor), {})
        rows.append({
            "frame": frame,
            "actor": actor,
            "candidate_index": index,
            "status": status,
            "table_size": entry.get("candidate_table_size"),
            "action_flags_494": entry.get("action_flags_494"),
            "state_flags": entry.get("state_flags"),
            "sampled_action": sampled.get((frame, actor)),
        })

    payload = {
        "entries": len(entries),
        "selections": len(selected),
        "candidate_counts": [
            {"candidate_index": index, "status": status, "count": count}
            for (index, status), count in sorted(counts.items())
        ],
        "rows": rows,
    }
    if args.json:
        args.json.write_text(json.dumps(payload, indent=2) + "\n")

    print(f"entries={len(entries)} selections={len(selected)}")
    print("| candidato | acción | veces |")
    print("|---:|---:|---:|")
    for (index, status), count in sorted(counts.items()):
        print(f"| {index} | {status} | {count} |")
    if rows:
        print("\n| frame | actor | candidato | acción | tabla |")
        print("|---|---|---|---:|---:|")
        for row in rows:
            print(f"| {row['frame']} | {row['actor']:#010x} | "
                  f"{row['candidate_index']} | {row['status']} | "
                  f"{row['table_size']} |")


if __name__ == "__main__":
    main()
