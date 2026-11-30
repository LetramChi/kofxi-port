#!/usr/bin/env python3
"""Compare a projectile contact capture with two individual shot controls."""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load_run(path):
    meta = json.loads((path / "scenario.json").read_text())
    if meta["status"] != "complete" or meta["returncode"] != 0:
        raise ValueError(f"Incomplete capture: {path}")
    events = [json.loads(s) for s in (path / "events.ndjson").read_text().splitlines()]
    samples = [e for e in events if e["kind"] == "sample"]
    if [e["fight_frame"] for e in samples] != list(range(180)):
        raise ValueError(f"Expected all 180 fight samples: {path}")
    origin = samples[0]["frame"]
    trace = path / "uni-probe/events.ndjson"
    probe = [json.loads(s) for s in trace.read_text().splitlines()]
    if any(e["kind"] == "truncated" for e in probe):
        raise ValueError(f"Truncated probe: {path}")
    queues = [{**e, "fight_frame": e["frame"] - origin}
              for e in probe if e["kind"] == "collision_queue_args"]
    health = [[p["health"] for p in e["players"]] for e in samples]
    return {"path": str(path), "binary_sha256": meta["binary_sha256"],
            "trace_sha256": digest(trace), "samples_sha256": digest(path / "events.ndjson"),
            "counts": dict(Counter(e["kind"] for e in probe)),
            "queues": queues, "health_start": health[0], "health_end": health[-1],
            "health_changes": [{"fight_frame": samples[i]["fight_frame"], "health": h}
                               for i, h in enumerate(health) if i and h != health[i-1]]}


def owner(ram, box):
    matches = []
    for index in range(12):
        base = struct.unpack_from("<I", ram, 0x217FD0 + index * 4)[0]
        if base >> 24 != 0x8C or (base & 0xFFFFFF) > len(ram) - 0x600:
            continue
        relative = box - base - 0x314
        if relative < 0 or relative >= 60 or relative % 10:
            continue
        off = base & 0xFFFFFF
        matches.append({"table_index": index, "object": base, "box_slot": relative // 10,
                        "descriptor": struct.unpack_from("<I", ram, off + 0xDC)[0],
                        "character_id": ram[off + 0xEA],
                        "action_id": struct.unpack_from("<H", ram, off + 0xEC)[0],
                        "active_box_mask": ram[off + 0x39E] & 0x3F,
                        "x": struct.unpack_from("<h", ram, off)[0],
                        "y": struct.unpack_from("<h", ram, off + 2)[0]})
    unique = {row["object"]: row for row in matches}
    if len(unique) != 1:
        raise ValueError(f"Cannot uniquely link box {box:#x} to a live object")
    return next(iter(unique.values()))


def uni_box_sources(path, pattern):
    raw = path.read_bytes()
    uni = UNIFile.parse(raw)
    section = uni.sections[10]
    data = section.data
    capacity = struct.unpack_from("<I", data)[0]
    starts = struct.unpack_from(f"<{capacity}I", data, 4)
    boundaries = sorted(set(starts) | {len(data)})
    matches = []
    offset = 0
    while (offset := data.find(pattern, offset)) >= 0:
        anims = [i for i, start in enumerate(starts)
                 if start <= offset < next((b for b in boundaries if b > start), len(data))]
        matches.append({"section_offset": offset, "file_offset": section.offset + offset,
                        "animation_candidates": anims})
        offset += 1
    if not matches:
        raise ValueError(f"No source geometry for {pattern.hex()} in {path}")
    return {"file": str(path), "sha256": hashlib.sha256(raw).hexdigest(),
            "bytes": pattern.hex(), "matches": matches,
            "status": "exact_raw_geometry_match; no UNI read attribution in this trace"}


def analyze(clash, ash, iori):
    runs = [load_run(p) for p in (clash, ash, iori)]
    if len({r["binary_sha256"] for r in runs}) != 1:
        raise ValueError("Runs use different binaries")
    pair = runs[0]["queues"]
    if (len(pair) != 2 or pair[0]["fight_frame"] != pair[1]["fight_frame"] or
            (pair[0]["box1"], pair[0]["box2"]) != (pair[1]["box2"], pair[1]["box1"])):
        raise ValueError("Expected two reciprocal accepted projectile contacts")
    if any(bytes.fromhex(e[key])[4] != 0x10 for e in pair for key in ("box1_bytes", "box2_bytes")):
        raise ValueError("Unexpected box type in reciprocal contact")
    if runs[0]["health_changes"] or runs[0]["health_start"] != [112, 112]:
        raise ValueError("Simultaneous trial has unexpected health changes")
    if not (runs[1]["health_end"][1] < 112 and runs[2]["health_end"][0] < 112):
        raise ValueError("Both independent shots must cause damage")
    ram_path = clash / "capture-87-contact-87.ram"
    ram = ram_path.read_bytes()
    owners = [owner(ram, pair[0][key]) for key in ("box1", "box2")]
    if [o["character_id"] for o in owners] != [0, 31]:
        raise ValueError("Accepted contact is not between Ash and Iori objects")
    after_path = clash / "capture-89-contact-89.ram"
    after = after_path.read_bytes()
    ash_offset = owners[0]["object"] & 0xFFFFFF
    after_state = {
        "capture_fight_frame": 89,
        "ash_projectile_action": struct.unpack_from("<H", after, ash_offset + 0xEC)[0],
        "ash_active_box_mask": after[ash_offset + 0x39E] & 0x3F,
        "iori_projectile_in_table": owners[1]["object"] in
            struct.unpack_from("<12I", after, 0x217FD0),
        "ram_sha256": digest(after_path),
    }
    if (after_state["ash_projectile_action"] != 1 or after_state["ash_active_box_mask"] or
            after_state["iori_projectile_in_table"]):
        raise ValueError("Expected Ash projectile deactivation and Iori object removal")
    return {"status": "confirmed_specific_pair_contact_and_neutralization",
            "scope": "Ash Ventose LP (188) vs Iori runtime action 191; input timing in tracked scenarios",
            "runs": runs, "accepted_contact_frame": pair[0]["fight_frame"],
            "owners_before_contact": owners, "ownership_ram_sha256": digest(ram_path),
            "post_contact": after_state,
            "uni_geometry_sources": [
                uni_box_sources(ROOT / "fs_extracted/0004_0000.UNI", bytes.fromhex("3f101c001e10")),
                uni_box_sources(ROOT / "fs_extracted/0066_001F.UNI", bytes.fromhex("3f100e001c14"))],
            "limitations": ["No universal projectile priority/durability rule has been decoded.",
                            "The PS2-derived name projVuln for box type 0x10 is not a complete Atomiswave type map.",
                            "Exact raw UNI geometry matches do not establish an instruction-level read link."]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("clash", type=Path)
    parser.add_argument("ash", type=Path)
    parser.add_argument("iori", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    result = analyze(args.clash, args.ash, args.iori)
    args.out.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n")
    print(result["status"], "contact frame", result["accepted_contact_frame"])


if __name__ == "__main__":
    main()
