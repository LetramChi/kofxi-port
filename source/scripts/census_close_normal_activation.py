#!/usr/bin/env python3
"""Census of close-normal activation windows from extracted UNI files.

Reads Section 5 (action dispatch), Section 4 (action bytecode) and Section 10
(animation table), then reports the explicit attack-box activation window for
the four close normals (actions 88/91/94/97) of every character found in
``fs_extracted``.

The output is static evidence only: it says which animation records carry an
attack box and how many ticks each lasts. It does not prove runtime contact,
pushback or damage.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402
from audit_sec4_action_links import parse_sec4, parse_sec5  # noqa: E402

CLOSE_NORMALS = (88, 91, 94, 97)


def _windows(records: list) -> list[dict]:
    """Return contiguous attack-box windows in action-frame ticks."""
    windows: list[dict] = []
    current = 0
    open_window = None
    for record in records:
        ticks = max(1, record.duration)
        # Bit 0 of hitbox_active is slot 0 (the attack slot). A record can keep
        # the slot active without repeating the box geometry, so this mask is
        # what the runtime exposes as active_box_mask & 1; an "explicit attack
        # box" test would stop early (e.g. Oswald 94/97).
        attack = bool(record.hitbox_active & 1)
        if attack and open_window is None:
            open_window = {"start": current, "ticks": 0, "records": 0}
        if attack:
            open_window["ticks"] += ticks
            open_window["records"] += 1
        elif open_window is not None:
            windows.append(open_window)
            open_window = None
        current += ticks
    if open_window is not None:
        windows.append(open_window)
    return windows


def audit_file(path: Path) -> dict:
    try:
        uni = UNIFile.parse(path.read_bytes())
    except ValueError as exc:
        return {"file": path.name, "status": f"parse_error: {exc}"}
    if not {4, 5, 10} <= uni.sections.keys():
        return {"file": path.name, "status": "missing_section"}
    scripts = parse_sec4(uni.sections[4].data)
    dispatch = {item["action_id"]: item["sec4_entry"] for item in parse_sec5(uni.sections[5].data)}
    animations = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
    rows = []
    for action_id in CLOSE_NORMALS:
        entry = dispatch.get(action_id)
        if entry is None or entry >= len(scripts):
            rows.append({"action": action_id, "status": "no_dispatch"})
            continue
        words = scripts[entry]
        anim_ids = [words[i + 1] for i, word in enumerate(words[:-1]) if word == 0xA001]
        records = [r for anim_id in anim_ids for r in animations[anim_id].records
                   if anim_id in animations]
        if not records:
            rows.append({"action": action_id, "anim_ids": anim_ids,
                         "status": "no_animation_records"})
            continue
        rows.append({
            "action": action_id,
            "anim_ids": anim_ids,
            "status": "ok" if any(w for w in _windows(records)) else "no_attack_box",
            "windows": _windows(records),
            "total_ticks": sum(max(1, r.duration) for r in records),
        })
    return {"file": path.name, "status": "ok", "actions": rows}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dir", default=str(ROOT / "fs_extracted"))
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    files = sorted(Path(args.dir).glob("*.UNI"))
    results = [audit_file(p) for p in files]
    ok = [r for r in results if r.get("status") == "ok"]
    if args.json:
        print(json.dumps(results, indent=2))
        return
    print(f"{'UNI':16s} {'action':>6s} {'anim':>6s} {'window(s)':>28s} {'status':s}")
    for result in results:
        for row in result.get("actions", []):
            if row["status"] != "ok":
                print(f"{result['file']:16s} {row['action']:6d} {'-':>6s} {'-':>28s} {row['status']}")
                continue
            anims = ",".join(str(a) for a in row["anim_ids"])
            windows = " ".join(f"{w['start']}+{w['ticks']}" for w in row["windows"])
            print(f"{result['file']:16s} {row['action']:6d} {anims:>6s} {windows:>28s} ok")
    print(f"\n{len(files)} files, {len(ok)} parsed with actions")


if __name__ == "__main__":
    main()
