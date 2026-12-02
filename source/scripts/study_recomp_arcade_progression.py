#!/usr/bin/env python3
"""Index observed arcade boundaries without inferring a winner from health alone."""
import argparse
import hashlib
import json
from pathlib import Path


def study(path):
    scenes, replacements, zero_health = [], [], []
    actor_health_boundaries = []
    last = None
    frames = 0
    for line in path.open():
        row = json.loads(line)
        if row.get("kind") != "frame":
            continue
        if last is not None and row["frame"] != last["frame"] + 1:
            raise ValueError(f"Noncontiguous frames at {row['frame']}")
        if last is None or row["scene"] != last["scene"]:
            if scenes:
                scenes[-1]["last_frame"] = last["frame"]
            scenes.append({"scene": row["scene"],
                           "scene_word_27cb64": row["scene"] & 65535,
                           "adjacent_word_27cb66": row["scene"] >> 16,
                           "first_frame": row["frame"],
                           "entry_pc": f"0x{row['pc']:08X}",
                           "entry_pr": f"0x{row['pr']:08X}"})
        prior = {f["player"]: f for f in last["fighters"]} if last else {}
        for fighter in row["fighters"]:
            old = prior.get(fighter["player"])
            if old is None:
                continue
            identity = lambda f: (f["object"], f["char_id"])
            if identity(old) != identity(fighter):
                replacements.append({"frame": row["frame"], "scene": row["scene"],
                                     "player": fighter["player"], "before": old,
                                     "after": fighter})
            if (identity(old) == identity(fighter) and fighter["object"] != 0
                    and fighter["char_id"] != 255
                    and old["health"] > 0 and fighter["health"] == 0):
                zero_health.append({"frame": row["frame"], "scene": row["scene"],
                                    "player": fighter["player"], "before": old,
                                    "after": fighter, "pc": f"0x{row['pc']:08X}",
                                    "pr": f"0x{row['pr']:08X}"})
        previous_actors = {a["table"]: a for a in last.get("actors", [])} if last else {}
        for actor in row.get("actors", []):
            old = previous_actors.get(actor["table"])
            signed16 = lambda value: (value & 65535) - (65536 if value & 32768 else 0)
            if (old and old["object"] == actor["object"]
                    and signed16(old["health"]) > 0 and signed16(actor["health"]) <= 0):
                fields = ("table", "object", "side", "slot", "char_id", "health", "action")
                actor_health_boundaries.append({"frame": row["frame"], "scene": row["scene"],
                    "before": {key: old[key] for key in fields},
                    "after": {key: actor[key] for key in fields}})
        last = row
        frames += 1
    if last is None:
        raise ValueError("No frame samples")
    scenes[-1]["last_frame"] = last["frame"]
    return {"source": str(path), "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "frames": frames, "scene_segments": scenes,
            "fighter_identity_changes": replacements,
            "positive_to_zero_health": zero_health,
            "actor_positive_to_nonpositive_signed16_health": actor_health_boundaries,
            "limits": ["Observed frame samples, not recovered gameplay C",
                       "Health reaching zero does not prove KO/winner/progression",
                       "Sampled PC/PR identify observation points, not causal callbacks",
                       "Actor state_timer is not assumed to be the round clock",
                       "Raw scene is a 32-bit sample of two adjacent words; high word not universally certified previous state",
                       "Exported char_id fields are retained raw, not certified roster identities",
                       "fighters may omit opponent; actor table scanned separately"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("events", type=Path, nargs="+")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    result = {"captures": [study(path) for path in args.events]}
    args.out.write_text(json.dumps(result, indent=2) + "\n")
    for capture in result["captures"]:
        print(f"{capture['source']}: {capture['frames']} frames, "
              f"{len(capture['scene_segments'])} scene segments, "
              f"{len(capture['positive_to_zero_health'])} health-zero boundaries, "
              f"{len(capture['actor_positive_to_nonpositive_signed16_health'])} actor signed-health boundaries")


if __name__ == "__main__":
    main()
