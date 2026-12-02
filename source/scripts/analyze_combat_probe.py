#!/usr/bin/env python3
"""Analyze controlled combat captures without guessing UNI semantics.

The analyzer reports resource deltas, attack-contact candidates, action
episodes, and source-to-destination action transitions.  A delta is evidence
of an observed effect; it becomes ``confirmed`` only after the same action is
compared across hit, block, and whiff captures.
"""
from __future__ import annotations

import argparse
import json
from collections import defaultdict
from pathlib import Path


def load(path: Path) -> list[dict]:
    with path.open(encoding="utf-8") as stream:
        return [json.loads(line) for line in stream if line.strip()]


def episodes(rows: list[dict], side: str) -> list[dict]:
    result = []
    current = None
    for row in rows:
        action = row[side]["actionID"]
        if current is None or current["actionID"] != action:
            current = {"actionID": action, "start": row["sample"], "end": row["sample"], "frames": []}
            result.append(current)
        current["end"] = row["sample"]
        current["frames"].append(row["sample"])
    return result


def resource_deltas(rows: list[dict], attacker: str, defender: str) -> dict:
    events = []
    for before, after in zip(rows, rows[1:]):
        a = before[attacker]
        d0, d1 = before[defender]["resource"], after[defender]["resource"]
        delta = {key: d1[key] - d0[key] for key in ("health", "visibleHealth", "stun_counter", "guard_counter")}
        if any(delta.values()):
            events.append({
                "sample": after["sample"],
                "attacker_action": a["actionID"],
                "attacker_frame_id": a["frame_id"],
                "defender_action": after[defender]["actionID"],
                "delta": delta,
            })
    return {"events": events, "count": len(events)}


def attack_windows(rows: list[dict], side: str) -> list[dict]:
    windows = []
    for row in rows:
        player = row[side]
        # hitbox_bytes is intentionally raw; bit 0 in hitboxesActive is the
        # established attack slot convention.  This is a contact candidate,
        # never a hit confirmation by itself.
        if player["hitboxesActive"] & 0x01:
            windows.append({"sample": row["sample"], "actionID": player["actionID"], "frame_id": player["frame_id"]})
    return windows


def transitions(rows: list[dict], side: str, max_gap: int = 8) -> list[dict]:
    result = []
    last = None
    for row in rows:
        action = row[side]["actionID"]
        if last is not None and action != last["action"]:
            gap = row["sample"] - last["sample"]
            if gap <= max_gap:
                result.append({"sample": row["sample"], "from": last["action"], "to": action, "gap": gap})
        last = {"action": action, "sample": row["sample"]}
    return result


def analyze(rows: list[dict], attacker: str, defender: str) -> dict:
    return {
        "samples": len(rows),
        "attacker": attacker,
        "defender": defender,
        "episodes": episodes(rows, attacker),
        "resource_deltas": resource_deltas(rows, attacker, defender),
        "attack_windows": attack_windows(rows, attacker),
        "transitions": transitions(rows, attacker),
        "confidence": {
            "damage": "observed-delta-only",
            "hitstun_blockstun": "observed-counter-delta-only",
            "cancel": "candidate-transition-only",
        },
    }


def report(result: dict) -> str:
    lines = ["# Resultado de sonda de combate", "", f"- Muestras: {result['samples']}",
             f"- Atacante: {result['attacker']} · defensor: {result['defender']}", "",
             "## Deltas observados", "", "| muestra | acción atacante | frame_id | acción defensor | Δvida | Δvida visible | Δstun | Δguard |", "|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for event in result["resource_deltas"]["events"]:
        d = event["delta"]
        lines.append(f"| {event['sample']} | {event['attacker_action']} | {event['attacker_frame_id']} | {event['defender_action']} | {d['health']} | {d['visibleHealth']} | {d['stun_counter']} | {d['guard_counter']} |")
    lines += ["", "## Transiciones rápidas", "", "| muestra | desde | hacia | separación |", "|---:|---:|---:|---:|"]
    for item in result["transitions"]:
        lines.append(f"| {item['sample']} | {item['from']} | {item['to']} | {item['gap']} |")
    lines += ["", "Las transiciones son candidatas a cancelamiento hasta compararlas con el mismo input fuera de ventana. Los deltas de recursos requieren capturas equivalentes de hit, block y whiff para promover daño o stun a `confirmed`.", ""]
    return "\n".join(lines)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("capture", type=Path)
    ap.add_argument("--attacker", default="P1", choices=("P1", "P2"))
    ap.add_argument("--defender", default="P2", choices=("P1", "P2"))
    ap.add_argument("--json", type=Path)
    ap.add_argument("--report", type=Path)
    args = ap.parse_args()
    result = analyze(load(args.capture), args.attacker, args.defender)
    if args.json:
        args.json.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    if args.report:
        args.report.write_text(report(result), encoding="utf-8")
    print(json.dumps({"samples": result["samples"], "resource_events": result["resource_deltas"]["count"], "transitions": len(result["transitions"])}, ensure_ascii=False))


if __name__ == "__main__":
    main()
