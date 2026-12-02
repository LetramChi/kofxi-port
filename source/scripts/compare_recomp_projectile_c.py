#!/usr/bin/env python3
"""Compare projectile gameplay, live objects and accepted pairs in guest vs C."""
from __future__ import annotations

import argparse
import gzip
import hashlib
import json
from pathlib import Path
import re


def read_bytes(path):
    return path.read_bytes() if path.exists() else gzip.decompress(Path(str(path) + ".gz").read_bytes())


def digest(path):
    return hashlib.sha256(read_bytes(path)).hexdigest()


def load(path):
    meta = json.loads((path / "scenario.json").read_text())
    if meta.get("status") != "complete" or meta.get("returncode") != 0:
        raise ValueError(f"Incomplete run: {path}")
    if meta.get("versus_sample_objects") != "1":
        raise ValueError(f"Live-object sampling was not enabled: {path}")
    events = [json.loads(s) for s in read_bytes(path / "events.ndjson").decode().splitlines()]
    samples = [e for e in events if e["kind"] == "sample"]
    if [e["fight_frame"] for e in samples] != list(range(meta["duration_frames"])):
        raise ValueError(f"Missing or nonconsecutive samples: {path}")
    for sample in samples:
        if len(sample["players"]) != 2 or not sample.get("objects"):
            raise ValueError(f"Missing player/live-object state: {path}")
        if any(len(bytes.fromhex(obj["ram_hex"])) != 0x600 for obj in sample["objects"]):
            raise ValueError(f"Invalid object RAM span: {path}")
    probe = [json.loads(s) for s in read_bytes(path / "uni-probe/events.ndjson").decode().splitlines()]
    if any(e["kind"] == "truncated" for e in probe):
        raise ValueError(f"Truncated probe: {path}")
    return meta, events, samples, probe


def contact(event, origin):
    return {"fight_frame": event["frame"] - origin,
            **{key: event[key] for key in ("box1", "box2", "box1_bytes", "box2_bytes")}}


def compare(baseline, candidate, require_damage=False, require_p1_action=None, classifier_increment=False, cancel_increment=False, gate_increment=False, require_p2_action=None, expect_no_contacts=False, sec4_increment=False, creation_increment=False, required_creation_callers=None, creation_chain_increment=False):
    if required_creation_callers is not None and not (creation_increment or creation_chain_increment):
        raise ValueError("Creation caller requirements need --creation-increment")
    if expect_no_contacts and (require_damage or (require_p1_action is None and require_p2_action is None)):
        raise ValueError("No-contact control requires an explicit action and cannot require damage")
    bm, be, bs, bp = load(baseline)
    cm, ce, cs, _ = load(candidate)
    if require_p1_action is not None:
        for path, samples in ((baseline, bs), (candidate, cs)):
            if not any(sample["players"][0]["actionID"] == require_p1_action for sample in samples):
                raise ValueError(f"Required P1 action {require_p1_action} not observed: {path}")
    if require_p2_action is not None:
        for path, samples in ((baseline, bs), (candidate, cs)):
            if not any(sample["players"][1]["actionID"] == require_p2_action for sample in samples):
                raise ValueError(f"Required P2 action {require_p2_action} not observed: {path}")
    for key in ("seed", "duration_frames", "teams", "orders", "leaders", "binary_sha256"):
        if bm[key] != cm[key]:
            raise ValueError(f"Different run conditions: {key}")
    if sum((classifier_increment, cancel_increment, gate_increment, sec4_increment, creation_increment, creation_chain_increment)) > 1:
        raise ValueError("Select only one incremental function")
    if creation_chain_increment:
        if bm.get("manual_c_functions")!="all" or cm.get("manual_c_functions")!="all" or bm.get("experimental_creation_chain") or not cm.get("experimental_creation_chain"):
            raise ValueError("Require all-C baseline and creation-chain-only increment")
        for key in ("experimental_sec4_creation_callers","experimental_sec4_a000","experimental_action_classification","experimental_cancel_classification","experimental_resource_gate"):
            if bm.get(key)!=cm.get(key):raise ValueError(f"Unexpected experimental selection difference: {key}")
    elif creation_increment:
        if (bm.get("manual_c_functions") != "all" or cm.get("manual_c_functions") != "all" or
                bm.get("experimental_sec4_creation_callers") or not cm.get("experimental_sec4_creation_callers")):
            raise ValueError("Require all-C baseline and creation-caller-only increment")
        for key in ("experimental_sec4_a000", "experimental_action_classification", "experimental_cancel_classification", "experimental_resource_gate"):
            if bm.get(key) != cm.get(key):
                raise ValueError(f"Unexpected experimental selection difference: {key}")
    elif sec4_increment:
        if (bm.get("manual_c_functions") != "all" or cm.get("manual_c_functions") != "all" or
                bm.get("experimental_sec4_a000") or not cm.get("experimental_sec4_a000")):
            raise ValueError("Require all-C baseline and A000-only experimental increment")
        for key in ("experimental_action_classification", "experimental_cancel_classification", "experimental_resource_gate"):
            if bm.get(key) != cm.get(key):
                raise ValueError(f"Unexpected experimental selection difference: {key}")
    elif gate_increment:
        if (bm.get("manual_c_functions") != "all" or cm.get("manual_c_functions") != "all" or
                not bm.get("experimental_action_classification") or not cm.get("experimental_action_classification") or
                not bm.get("experimental_cancel_classification") or not cm.get("experimental_cancel_classification") or
                bm.get("experimental_resource_gate") or not cm.get("experimental_resource_gate")):
            raise ValueError("Require both classifier baseline and resource-gate-only increment")
    elif cancel_increment:
        if (bm.get("manual_c_functions") != "all" or cm.get("manual_c_functions") != "all" or
                not bm.get("experimental_action_classification") or not cm.get("experimental_action_classification") or
                bm.get("experimental_cancel_classification") or not cm.get("experimental_cancel_classification")):
            raise ValueError("Require classifier baseline and cancel-only experimental increment")
    elif classifier_increment:
        if (bm.get("manual_c_functions") != "all" or cm.get("manual_c_functions") != "all" or
                bm.get("experimental_action_classification") or not cm.get("experimental_action_classification") or
                bm.get("experimental_cancel_classification") != cm.get("experimental_cancel_classification")):
            raise ValueError("Require all-C baseline and classifier-only experimental increment")
    elif bm.get("manual_c_functions") or cm.get("manual_c_functions") != "all":
        raise ValueError("Require guest baseline and candidate with KOFXI_C_FUNCS=all")
    if not gate_increment and bm.get("experimental_resource_gate") != cm.get("experimental_resource_gate"):
        raise ValueError("Unexpected resource-gate selection difference")
    for filename in ("scenario.native", "console-flash.bin"):
        if digest(baseline / filename) != digest(candidate / filename):
            raise ValueError(f"Different initial conditions: {filename}")
    if not creation_chain_increment and bm.get("experimental_creation_chain") != cm.get("experimental_creation_chain"):
        raise ValueError("Unexpected creation-chain selection difference")
    if not creation_increment and bm.get("experimental_sec4_creation_callers") != cm.get("experimental_sec4_creation_callers"):
        raise ValueError("Unexpected creation-caller selection difference")
    stderr = (candidate / "stderr.txt").read_text()
    entered = {}
    for name in re.findall(r"kofxi C override entered: 0x[0-9a-f]+ (\w+)", stderr):
        entered[name] = entered.get(name, 0) + 1
    required = {"uni_select_input_action"}
    if not expect_no_contacts:
        required.add("uni_record_contact_pair")
    if creation_chain_increment:
        for caller in (required_creation_callers or ("a002","a003")):
            required.update(("uni_creation_effect_cpu","uni_effect_action_update_cpu") if caller=="a002" else ("uni_creation_projectile_cpu","uni_projectile_action_update_cpu"))
    if creation_increment:
        required.update("uni_script_" + name + "_cpu" for name in (required_creation_callers or ("a002", "a003")))
    if cm.get("experimental_sec4_a000") and not bm.get("experimental_sec4_a000"):
        required.add("uni_script_a000")
    if require_damage:
        required.add("uni_combat_compute_damage_effect")
    if missing := required - entered.keys():
        raise ValueError(f"Missing C entry evidence: {sorted(missing)}")
    bc = ([contact(e, bs[0]["frame"]) for e in be if e["kind"] == "manual_c_contact_pair"]
          if classifier_increment or cancel_increment or gate_increment or sec4_increment or creation_increment or creation_chain_increment else
          [contact(e, bs[0]["frame"]) for e in bp if e["kind"] == "collision_queue_args"])
    cc = [contact(e, cs[0]["frame"]) for e in ce if e["kind"] == "manual_c_contact_pair"]
    if expect_no_contacts and (bc or cc):
        raise ValueError("Expected no accepted contacts in either session")
    if not expect_no_contacts and (not bc or not cc):
        raise ValueError("Missing accepted contact evidence")
    player_differences = []
    object_differences = []
    byte_differences = []
    object_samples = 0
    temporary_samples = 0
    for a, b in zip(bs, cs):
        frame = a["fight_frame"]
        if a["players"] != b["players"]:
            player_differences.append({"fight_frame": frame,
                                       "baseline": a["players"], "candidate": b["players"]})
        ao = {o["object"]: o for o in a["objects"]}
        co = {o["object"]: o for o in b["objects"]}
        object_samples += len(ao)
        temporary_samples += sum(not (o["descriptor"] & 0x300) for o in ao.values())
        if ao.keys() != co.keys():
            object_differences.append({"fight_frame": frame, "reason": "live_object_set",
                                       "baseline": sorted(ao), "candidate": sorted(co)})
        for address in ao.keys() & co.keys():
            av = {k: v for k, v in ao[address].items() if k != "ram_hex"}
            cv = {k: v for k, v in co[address].items() if k != "ram_hex"}
            if av != cv:
                object_differences.append({"fight_frame": frame, "object": address,
                                           "baseline": av, "candidate": cv})
            ar, cr = bytes.fromhex(ao[address]["ram_hex"]), bytes.fromhex(co[address]["ram_hex"])
            changed = [i for i in range(0x600) if ar[i] != cr[i]]
            if changed:
                byte_differences.append({"fight_frame": frame, "object": address,
                                         "different_bytes": len(changed),
                                         "first_differences": [{"offset": i, "baseline": ar[i],
                                                                "candidate": cr[i]} for i in changed[:12]]})
    if gate_increment and not entered.get("uni_command_resources_available"):
        raise ValueError("Resource gate C entry not observed")
    if cancel_increment and not entered.get("uni_action_cancel_classification"):
        raise ValueError("Cancel classifier C entry not observed")
    if classifier_increment and not entered.get("uni_action_classification"):
        raise ValueError("Classifier C entry not observed")
    controls = bm.get("resource_controls", [])
    if controls != cm.get("resource_controls", []):
        raise ValueError("Different resource intervention configuration")
    br = [event for event in be if event["kind"] == "resource_override"]
    cr = [event for event in ce if event["kind"] == "resource_override"]
    for path, events in ((baseline, br), (candidate, cr)):
        if len(events) != len(controls):
            raise ValueError(f"Missing or extra resource intervention: {path}")
        for control in controls:
            matches = [event for event in events if event["player"] == control["player"] and
                       event["fight_frame"] == control["at"]]
            if (len(matches) != 1 or matches[0]["source"] != "host_diagnostic" or
                    matches[0]["after"] != [control["first"], control["second"]]):
                raise ValueError(f"Resource intervention differs from scenario: {path}")
    passed = not (player_differences or object_differences or byte_differences) and bc == cc and br == cr
    return {"status": "pass" if passed else "divergence", "baseline": str(baseline),
            "candidate": str(candidate), "binary_sha256": bm["binary_sha256"],
            "scenario_sha256": digest(baseline / "scenario.native"),
            "initial_flash_sha256": digest(baseline / "console-flash.bin"),
            "events_sha256": {"baseline": digest(baseline / "events.ndjson"),
                              "candidate": digest(candidate / "events.ndjson")},
            "probe_sha256": {"baseline": digest(baseline / "uni-probe/events.ndjson"),
                             "candidate": digest(candidate / "uni-probe/events.ndjson")},
            "required_p1_action": require_p1_action,
            "required_p2_action": require_p2_action,
            "expected_no_contacts": expect_no_contacts,
            "classifier_increment": classifier_increment,
            "cancel_increment": cancel_increment,
            "gate_increment": gate_increment,
            "sec4_increment": sec4_increment,
            "creation_increment": creation_increment,
            "required_creation_callers": list(required_creation_callers or ("a002", "a003")) if creation_increment else [],
            "creation_chain_increment": creation_chain_increment,
            "creation_chain_selection": {"baseline": bool(bm.get("experimental_creation_chain")), "candidate": bool(cm.get("experimental_creation_chain"))},
            "creation_callers_selection": {"baseline": bool(bm.get("experimental_sec4_creation_callers")), "candidate": bool(cm.get("experimental_sec4_creation_callers"))},
            "sec4_a000_selection": {"baseline": bool(bm.get("experimental_sec4_a000")), "candidate": bool(cm.get("experimental_sec4_a000"))},
            "resource_controls": controls, "resource_events_equal": br == cr,
            "resource_events": {"baseline": br, "candidate": cr},
            "frame_count": len(bs), "object_samples": object_samples,
            "temporary_object_samples": temporary_samples, "object_bytes_per_sample": 0x600,
            "player_difference_count": len(player_differences),
            "object_difference_count": len(object_differences),
            "object_ram_difference_samples": len(byte_differences),
            "first_player_difference": next(iter(player_differences), None),
            "first_object_difference": next(iter(object_differences), None),
            "first_object_ram_difference": next(iter(byte_differences), None),
            "contacts_equal": bc == cc, "contacts": {"baseline": bc, "candidate": cc},
            "manual_c_entry_counts": entered,
            "health_final": {"baseline": [p["health"] for p in bs[-1]["players"]],
                             "candidate": [p["health"] for p in cs[-1]["players"]]},
            "scope": "Per-fight-frame player fields, live-object membership and 0x600 bytes per live object, plus accepted contact pairs and box bytes. Global RAM, SH-4 register context, cycles and device state are not claimed equivalent."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--gate-increment", action="store_true")
    parser.add_argument("--cancel-increment", action="store_true")
    parser.add_argument("--classifier-increment", action="store_true")
    parser.add_argument("--require-damage", action="store_true")
    parser.add_argument("--require-p1-action", type=int)
    parser.add_argument("--require-p2-action", type=int)
    parser.add_argument("--expect-no-contacts", action="store_true")
    parser.add_argument("--sec4-increment", action="store_true")
    parser.add_argument("--creation-chain-increment", action="store_true")
    parser.add_argument("--creation-increment", action="store_true")
    parser.add_argument("--require-creation-caller", action="append", choices=("a002", "a003"), help="Required caller entries; default requires both")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    result = compare(args.baseline, args.candidate, args.require_damage, args.require_p1_action, args.classifier_increment, args.cancel_increment, args.gate_increment, args.require_p2_action, args.expect_no_contacts, args.sec4_increment, args.creation_increment, args.require_creation_caller, args.creation_chain_increment)
    args.out.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps({k: result[k] for k in ("status", "frame_count", "object_samples",
                     "temporary_object_samples", "contacts_equal", "first_player_difference",
                     "first_object_difference", "first_object_ram_difference")}))
    return 0 if result["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
