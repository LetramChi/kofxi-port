#!/usr/bin/env python3
"""Resume los .cmd/.cns/.air/.sff/.snd de los ports MUGEN de Ash, Shen y Oswald.

No interpreta el formato UNI ni valida gameplay: produce un inventario
semántico para contrastar qué categorías conviene buscar en los sidecars UNI.
"""
import argparse
import json
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CHARS = {
    "Ash": ROOT / "mugen/Ash-KOFXI/Ash-KOFXI.def",
    "Shen": ROOT / "mugen/Shen/Shen.def",
    "Oswald": ROOT / "mugen/oswald_ai/Oswald_XI.def",
}
SIDECARS = {
    "Ash": "0004_0000.UNI.mapped.json",
    "Shen": "0008_0002.UNI.mapped.json",
    "Oswald": "0006_0001.UNI.mapped.json",
}


def read(path):
    return path.read_text(encoding="latin-1", errors="replace").splitlines()


def sections(lines):
    current, block = None, []
    for raw in lines:
        line = raw.split(";", 1)[0].strip()
        if not line:
            continue
        match = re.match(r"^\[(.+)\]$", line)
        if match:
            if current is not None:
                yield current, block
            current, block = match.group(1).strip().lower(), []
        elif current is not None:
            block.append(line)
    if current is not None:
        yield current, block


def kv(block):
    out = []
    for line in block:
        if "=" in line:
            key, value = line.split("=", 1)
            out.append((key.strip().lower(), value.strip()))
    return out


def def_files(path):
    files = {}
    for section, block in sections(read(path)):
        if section != "files":
            continue
        for key, value in kv(block):
            if (key in ("cmd", "cns", "st", "sprite", "anim", "sound")
                    or re.fullmatch(r"st\d+", key)):
                files.setdefault(key, []).append(value.replace("\\", "/"))
    return files


def classify_command(command):
    tokens = [token.strip() for token in re.split(r"[,+]", command) if token.strip()]
    directions = [token for token in tokens
                  if token.upper() in ("B", "DB", "D", "DF", "F", "UF", "U", "UB")]
    buttons = [token for token in tokens if token.lower() in ("a", "b", "c", "x", "y", "z", "s")]
    classes = []
    if "~" in command:
        classes.append("release")
    if "/" in command:
        classes.append("hold")
    if "$" in command:
        classes.append("any-start")
    if "+" in command:
        classes.append("simultaneous")
    if re.search(r"~?\d+", command):
        classes.append("time")
    normalized = re.sub(r"\s+", "", command).upper()
    if re.search(r"D,?DF,?F|D,DF,F", normalized):
        classes.append("QCF")
    if re.search(r"D,?DB,?B|D,DB,B", normalized):
        classes.append("QCB")
    if re.search(r"F,?D,?DF|F,D,DF", normalized):
        classes.append("DP")
    if re.search(r"B,?D,?DB|B,D,DB", normalized):
        classes.append("RDP")
    if len(buttons) >= 2:
        classes.append("multi-button")
    if not classes:
        classes.append("other")
    return classes


def analyze_cmd(path):
    commands, moves, definitions = [], [], {}
    for section, block in sections(read(path)):
        if section == "command":
            data = dict(kv(block))
            commands.append(data)
            if data.get("name") and data.get("command"):
                name = data["name"].strip().strip('"').lower()
                definitions[name] = data["command"].strip().strip('"')
        elif section.startswith("state"):
            data = dict(kv(block))
            if data.get("type", "").lower() != "changestate":
                continue
            value = data.get("value", "")
            if not re.fullmatch(r"-?\d+", value):
                continue
            label = section.split(",", 1)[1].strip() if "," in section else ""
            used = []
            for key, text in kv(block):
                if key.startswith("trigger"):
                    used += re.findall(r'command\s*!?=\s*"([^"]+)"', text)
            moves.append({"state": int(value), "label": label, "commands": used})
    real = [command for command in commands
            if not command.get("name", "").lower().startswith("ai")]
    used = [name for move in moves for name in move["commands"]
            if not name.lower().startswith("ai")]
    patterns = Counter()
    resolved = Counter()
    for name in used:
        raw = definitions.get(name.lower(), name)
        resolved[raw] += 1
        for item in classify_command(raw):
            patterns[item] += 1
    return {"commands": real, "moves": moves, "used": used,
            "definitions": definitions, "patterns": patterns, "resolved": resolved}


def analyze_cns(paths):
    data, statedefs = {}, []
    controller_types, hitdef_keys = Counter(), Counter()
    hitdef_samples, triggers = [], 0
    states = set()
    state_map = {}
    for path in paths:
        for section, block in sections(read(path)):
            if section in ("data", "size", "velocity", "movement"):
                for key, value in kv(block):
                    data.setdefault(section, {})[key] = value
            match = re.match(r"statedef\s+(-?\d+)", section)
            if match:
                state = int(match.group(1))
                states.add(state)
                values = dict(kv(block))
                statedefs.append({"state": state, **values})
                state_map.setdefault(state, {"statedef": {}, "controllers": []})["statedef"] = values
                continue
            match = re.match(r"state\s+(-?\d+)", section)
            if not match:
                continue
            state = int(match.group(1))
            values = dict(kv(block))
            controller = values.get("type", "").lower()
            controller_types[controller] += 1
            triggers += sum(1 for key, _ in kv(block) if key.startswith("trigger"))
            state_map.setdefault(state, {"statedef": {}, "controllers": []})["controllers"].append(values)
            if controller == "hitdef":
                hitdef_samples.append({"state": state, **values})
                for key in values:
                    if not key.startswith("trigger") and key != "type":
                        hitdef_keys[key] += 1
    return {"data": data, "statedefs": statedefs, "states": sorted(states),
            "controllers": controller_types, "hitdefs": hitdef_samples,
            "hitdef_keys": hitdef_keys, "triggers": triggers, "state_map": state_map}


def analyze_air(path):
    actions, current = [], None
    frames = 0
    boxes = Counter()
    pending_clsn1 = 0
    for line in read(path):
        line = line.split(";", 1)[0].strip()
        if not line:
            continue
        match = re.match(r"\[begin action (-?\d+)\]", line, re.I)
        if match:
            current = {"action": int(match.group(1)), "frames": 0,
                       "clsn1": 0, "clsn2": 0, "time": 0,
                       "durations": [], "attack_flags": []}
            actions.append(current)
            pending_clsn1 = 0
            continue
        if current is None:
            continue
        match = re.match(r"clsn([12])\s*:\s*(\d+)", line, re.I)
        if match:
            count = int(match.group(2))
            current["clsn" + match.group(1)] += count
            boxes["clsn" + match.group(1)] += count
            if match.group(1) == "1":
                pending_clsn1 = count
            continue
        if line.lower().startswith("loopstart") or re.match(r"clsn[12]\[", line, re.I):
            continue
        parts = [part.strip() for part in line.split(",")]
        if len(parts) >= 5 and all(re.fullmatch(r"-?\d+", part) for part in parts[:5]):
            duration = int(parts[4])
            current["durations"].append(duration)
            current["attack_flags"].append(pending_clsn1 > 0)
            pending_clsn1 = 0
            frames += 1
            current["frames"] += 1
            current["time"] += duration
    return {"actions": actions, "frames": frames, "boxes": boxes}


def header(path):
    blob = path.read_bytes()[:64]
    if blob.startswith(b"ElecbyteSpr"):
        return {"kind": "sff", "version": blob[12:16].hex(),
                "sprites": int.from_bytes(blob[16:20], "little"),
                "palettes": int.from_bytes(blob[20:24], "little")}
    if blob.startswith(b"ElecbyteSnd"):
        return {"kind": "snd", "version": blob[12:16].hex(),
                "sounds": int.from_bytes(blob[16:20], "little")}
    return None


def uni_overlap(air, sidecar):
    animations = {animation["anim_id"]: animation
                  for animation in sidecar["maps"]["sec10"]["animations"]}
    same = exact = near = 0
    for action in air["actions"]:
        other = animations.get(action["action"])
        if not other:
            continue
        same += 1
        frames = len(other.get("records", []))
        duration = sum(record.get("duration", 0) for record in other.get("records", []))
        if frames == action["frames"]:
            exact += 1
        if abs(frames - action["frames"]) <= 2 and abs(duration - action["time"]) <= 2:
            near += 1
    return {"mugen_actions": len(air["actions"]), "same_anim_id": same,
            "frames_exact": exact, "frames_near": near}


def duration_matches(air, sidecar):
    animations = [{"id": animation["anim_id"],
                   "durations": [record.get("duration", 0) for record in animation.get("records", [])]}
                  for animation in sidecar["maps"]["sec10"]["animations"]]
    exact, unique, multi = [], [], 0
    for action in air["actions"]:
        if not action["durations"]:
            continue
        found = [animation["id"] for animation in animations
                 if animation["durations"] == action["durations"]]
        if not found:
            continue
        exact.append({"mugen_action": action["action"],
                      "frames": action["frames"], "uni_candidates": found[:8]})
        if len(found) == 1:
            unique.append({"mugen_action": action["action"], "uni": found[0]})
        else:
            multi += 1
    return {"exact_duration_sequences": len(exact), "unique": len(unique),
            "ambiguous": multi, "examples": exact[:20],
            "unique_examples": unique[:20]}


def uni_normals(sidecar):
    rows = (sidecar.get("maps", {}).get("combat_frame_data") or {}).get("rows", [])
    out = []
    for row in rows:
        name = row.get("name") or ""
        if not re.match(r"^[52][A-D]", name):
            continue
        out.append({
            "action_id": row.get("action_id"),
            "name": name,
            "anim_ids": row.get("anim_ids"),
            "sec4_entry": row.get("sec4_entry"),
            "startup": row.get("timing", {}).get("startup"),
            "active": row.get("timing", {}).get("active"),
            "recovery": row.get("timing", {}).get("recovery"),
            "timing_status": row.get("timing", {}).get("status"),
            "hit_damage": row.get("hit_damage", {}).get("value"),
            "damage_status": row.get("hit_damage", {}).get("status"),
        })
    return out


def summarize(name, defpath, uni_dir=None):
    files = def_files(defpath)
    cns_paths = []
    for key in ["cns"] + sorted(key for key in files if key.startswith("st") and key != "stcommon"):
        for value in files.get(key, []):
            path = (defpath.parent / value).resolve()
            if path.exists() and path not in cns_paths:
                cns_paths.append(path)
    cmd = analyze_cmd((defpath.parent / files["cmd"][0]).resolve())
    cns = analyze_cns(cns_paths)
    air = analyze_air((defpath.parent / files["anim"][0]).resolve())
    air_map = {action["action"]: action for action in air["actions"]}
    chains = []
    for move in cmd["moves"]:
        record = cns["state_map"].get(move["state"])
        if not record:
            continue
        statedef = record["statedef"]
        controllers = record["controllers"]
        hitdef = next((item for item in controllers
                       if item.get("type", "").lower() == "hitdef"), None)
        anim = statedef.get("anim")
        if anim is None:
            for item in controllers:
                if item.get("type", "").lower() in ("changeanim", "changeanim2"):
                    if re.fullmatch(r"-?\d+", item.get("value", "")):
                        anim = int(item["value"])
                        break
        if anim is not None and re.fullmatch(r"-?\d+", str(anim)):
            anim = int(anim)
        else:
            anim = None
        action = air_map.get(anim)
        chains.append({
            "state": move["state"],
            "label": move["label"],
            "commands": [cmd["definitions"].get(name.lower(), name) for name in move["commands"]],
            "anim": anim,
            "frames": action["frames"] if action else None,
            "time": action["time"] if action else None,
            "clsn1": action["clsn1"] if action else None,
            "clsn2": action["clsn2"] if action else None,
            "hitdef": ({key: value for key, value in hitdef.items()
                        if not key.startswith("trigger") and key != "type"} if hitdef else None),
        })
    coverage = {
        "change_states": len(cmd["moves"]),
        "with_statedef": sum(1 for chain in chains if chain["state"]),
        "with_anim": sum(1 for chain in chains if chain["anim"] is not None),
        "with_hitdef": sum(1 for chain in chains if chain["hitdef"]),
        "with_air": sum(1 for chain in chains if chain["frames"] is not None),
        "with_attack_box": sum(1 for chain in chains if chain["clsn1"]),
    }
    overlap = None
    durations = None
    normals = None
    if uni_dir is not None:
        sidecar = uni_dir / SIDECARS[name]
        if sidecar.is_file():
            sidecar_data = json.loads(sidecar.read_text(encoding="utf-8"))
            overlap = uni_overlap(air, sidecar_data)
            durations = duration_matches(air, sidecar_data)
            normals = uni_normals(sidecar_data)
    return {
        "files": files,
        "commands": len([command for command in cmd["commands"]]),
        "moves": len(cmd["moves"]),
        "used_commands": len(set(cmd["used"])),
        "command_patterns": dict(cmd["patterns"]),
        "command_examples": [{"pattern": pattern, "count": count}
                             for pattern, count in cmd["resolved"].most_common(25)],
        "statedefs": len(cns["statedefs"]),
        "states_unique": len(cns["states"]),
        "controllers": dict(cns["controllers"].most_common(20)),
        "hitdefs": len(cns["hitdefs"]),
        "hitdef_keys": dict(cns["hitdef_keys"].most_common()),
        "triggers": cns["triggers"],
        "air_actions": len(air["actions"]),
        "air_frames": air["frames"],
        "air_clsn1_boxes": air["boxes"]["clsn1"],
        "air_clsn2_boxes": air["boxes"]["clsn2"],
        "air_actions_with_clsn1": sum(1 for action in air["actions"] if action["clsn1"]),
        "air_actions_with_clsn2": sum(1 for action in air["actions"] if action["clsn2"]),
        "data": cns["data"],
        "sprite": header((defpath.parent / files["sprite"][0]).resolve()),
        "sound": header((defpath.parent / files["sound"][0]).resolve()),
        "move_coverage": coverage,
        "move_chains": chains,
        "uni_overlap": overlap,
        "duration_matches": durations,
        "uni_normals": normals,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, help="Escribir el resumen JSON")
    parser.add_argument("--uni-dir", type=Path,
                        help="Directorio de sidecars UNI para comparar IDs de animación")
    args = parser.parse_args()
    summary = {name: summarize(name, path, args.uni_dir)
               for name, path in CHARS.items()}
    names = list(summary)
    hitdefs = {name: set(summary[name]["hitdef_keys"]) for name in names}
    controllers = {name: set(summary[name]["controllers"]) for name in names}
    summary["cross_character"] = {
        "hitdef_common": sorted(set.intersection(*hitdefs.values())),
        "hitdef_union": sorted(set.union(*hitdefs.values())),
        "hitdef_unique": {name: sorted(hitdefs[name] - set.union(
            *(hitdefs[other] for other in names if other != name))) for name in names},
        "controller_common": sorted(set.intersection(*controllers.values())),
        "controller_union": sorted(set.union(*controllers.values())),
        "controller_unique": {name: sorted(controllers[name] - set.union(
            *(controllers[other] for other in names if other != name))) for name in names},
    }
    text = json.dumps(summary, indent=2, ensure_ascii=False)
    if args.out:
        args.out.write_text(text + "\n")
    else:
        print(text)


if __name__ == "__main__":
    main()
