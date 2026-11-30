#!/usr/bin/env python3
"""Compare a translated KOF XI run with a selected manual-C function run."""

import argparse
import hashlib
import json
from pathlib import Path

VOLATILE_FIELDS = {"cycles", "event_index", "pc", "pc_context", "caller_return"}
INSTRUCTION_ONLY = {"distance_predicate"}


def load_json(path):
    return json.loads(path.read_text())


def load_events(root):
    path = root / "uni-probe" / "events.ndjson"
    if not path.exists():
        path = root / "events.ndjson"
    return [json.loads(line) for line in path.read_text().splitlines()]


def load_sample_events(root):
    """Sample events for the per-frame fighter RAM alignment.

    Those events and the `sample-<frame>-pN.ram` files come from the versus driver, while the
    probe log is a different stream with its own `sample` events; when a cell arms the probe,
    taking the alignment from the probe log looks for files nobody wrote and aborts with a
    misleading 'missing per-frame fighter RAM capture'.
    """
    path = root / "events.ndjson"
    if not path.exists():
        path = root / "uni-probe" / "events.ndjson"
    return [json.loads(line) for line in path.read_text().splitlines() if line.strip()]


def normalized(value):
    if isinstance(value, dict):
        return {key: normalized(item) for key, item in value.items()
                if key not in VOLATILE_FIELDS}
    if isinstance(value, list):
        return [normalized(item) for item in value]
    return value


def first_difference(left, right):
    if len(left) != len(right):
        return {"index": min(len(left), len(right)),
                "reason": "event_count", "left": len(left), "right": len(right)}
    for index, (a, b) in enumerate(zip(left, right)):
        if a != b:
            return {"index": index, "left": a, "right": b}
    return None


def probe_source_identity(baseline, candidate):
    base_analysis_path = baseline / "uni-probe" / "analysis.json"
    c_analysis_path = candidate / "uni-probe" / "analysis.json"
    base_probe_metadata_path = baseline / "uni-probe" / "metadata.json"
    c_probe_metadata_path = candidate / "uni-probe" / "metadata.json"
    if base_analysis_path.exists() != c_analysis_path.exists():
        raise ValueError("both runs must either provide UNI probe analysis or omit it")
    if base_analysis_path.exists():
        base_analysis = load_json(base_analysis_path)
        c_analysis = load_json(c_analysis_path)
        if base_analysis.get("source_sha256") != c_analysis.get("source_sha256"):
            raise ValueError("UNI source differs")
        return (base_analysis.get("source_sha256"), "matched_uni_probe_sha256",
                "uni-probe/events.ndjson")
    if base_probe_metadata_path.exists() != c_probe_metadata_path.exists():
        raise ValueError("both runs must either provide UNI probe metadata or omit it")
    if base_probe_metadata_path.exists():
        base_metadata = load_json(base_probe_metadata_path)
        c_metadata = load_json(c_probe_metadata_path)
        if base_metadata.get("uni_sha256") != c_metadata.get("uni_sha256"):
            raise ValueError("UNI probe source differs")
        return (base_metadata.get("uni_sha256"),
                "matched_uni_probe_metadata_sha256", "uni-probe/events.ndjson")
    return (None, "matched_binary_and_initial_flash_no_uni_probe", "events.ndjson")


def compare(baseline, candidate, function_name="uni_normal_attack_is_far",
            function_address="0x8c07ff10"):
    function_names = [name.strip() for name in function_name.split(",") if name.strip()]
    function_addresses = [address.strip() for address in function_address.split(",")
                          if address.strip()]
    if len(function_names) != len(function_addresses):
        raise ValueError("--function and --address must list the same number of entries")
    base_scenario = load_json(baseline / "scenario.json")
    c_scenario = load_json(candidate / "scenario.json")
    for key in ("seed", "duration_frames", "teams", "orders", "leaders", "binary_sha256"):
        if base_scenario.get(key) != c_scenario.get(key):
            raise ValueError(f"scenario mismatch for {key}")
    if base_scenario.get("status") != "complete" or c_scenario.get("status") != "complete":
        raise ValueError("both runs must be complete")
    if (baseline / "scenario.native").read_bytes() != (candidate / "scenario.native").read_bytes():
        raise ValueError("native input script differs")
    flash_hashes = [hashlib.sha256((root / "console-flash.bin").read_bytes()).hexdigest()
                    for root in (baseline, candidate)]
    if flash_hashes[0] != flash_hashes[1]:
        raise ValueError("initial board flash differs")
    selected = {token.strip() for token in
                c_scenario.get("manual_c_functions", "").split(",")}
    for name, address in zip(function_names, function_addresses):
        address_tokens = {address.lower(), address.upper()}
        if not selected.intersection({name, "all"} | address_tokens):
            raise ValueError(f"candidate did not record {name} as a manual C function")

    uni_sha256, source_identity, event_source = probe_source_identity(baseline, candidate)
    runtime_log = (candidate / "stderr.txt").read_text()
    entered_functions = []
    entered_function_counts = []
    for name, address in zip(function_names, function_addresses):
        entry = f"kofxi C override entered: {address.lower()} {name}"
        entry_count = runtime_log.count(entry)
        if entry_count:
            entered_functions.append({"address": address.lower(), "name": name})
            entered_function_counts.append({"address": address.lower(), "name": name,
                                            "entries": entry_count})
    if not entered_functions:
        raise ValueError("runtime log does not prove entry to any selected C override")

    base_events = load_events(baseline)
    c_events = load_events(candidate)
    instrumentation_only = set()
    if "uni_record_contact_pair" in function_names:
        # The recovered C call bypasses the per-instruction store observer at
        # PC 0x8C0B4D10; queue contents remain covered by fighter RAM compare.
        instrumentation_only.add("collision_queue_args")
    if "uni_combat_scaled_parameter" in function_names:
        # The helper's C reader does not perform the guest stack store used by
        # the probe to observe the original 0x8C0BCFEE return value.
        instrumentation_only.add("external_parameter_result")
    if "uni_combat_receiver_scale" in function_names:
        # The C override reads the existing C reader directly, bypassing the
        # original guest reader's stack-store observer.
        instrumentation_only.add("external_parameter_result")
    if "uni_combat_compute_damage_effect" in function_names:
        # The recovered top-level C calculator invokes its C parameter/map
        # helpers without the guest stack stores those observers watch.
        instrumentation_only.add("external_parameter_result")
    # Kinds that exist only because the original instructions ran: the per-read predicate trace and
    # the per-call notes of the C bridges. Instrumentation, not semantics.
    activates_transcribed = any(name.startswith("uni_8c") for name in function_names) or any(
        name in function_names for name in ("uni_normal_attack_is_far", "uni_record_contact_pair"))
    if activates_transcribed:
        # `manual_c_contact_pair` is emitted by the recovered path itself: the translated run has no
        # equivalent event, so it cannot be compared. The pair it describes is still covered by the
        # collision callbacks and the per-frame object RAM.
        instrumentation_only |= {"distance_predicate", "override_entry", "tramo_callee",
                                 "manual_c_contact_pair"}
    # Kinds that do carry semantics but are emitted by a store observer keyed on a guest store PC.
    # When a recovered C body performs those stores there is no such PC, so the events change and
    # cannot be compared as they are: they are neither equal evidence nor instrumentation to hide
    # silently. They are recorded as unverified observations with their counts, and a cell that
    # activates the module declares them.
    unverified_observations = {}
    if activates_transcribed:
        for kind in ("action_write", "pending_action_write", "action_selection_context",
                     "action_commit_args", "external_parameter_result"):
            base_count = sum(1 for event in base_events if event["kind"] == kind)
            c_count = sum(1 for event in c_events if event["kind"] == kind)
            if base_count or c_count:
                unverified_observations[kind] = {"baseline_events": base_count,
                                                 "candidate_events": c_count}
            instrumentation_only.add(kind)
    base_samples = [normalized(e) for e in load_sample_events(baseline) if e["kind"] == "sample"]
    c_samples = [normalized(e) for e in load_sample_events(candidate) if e["kind"] == "sample"]
    base_observable = [normalized(e) for e in base_events
                       if e["kind"] not in INSTRUCTION_ONLY | instrumentation_only | {"sample"}]
    c_observable = [normalized(e) for e in c_events
                    if e["kind"] not in INSTRUCTION_ONLY | instrumentation_only | {"sample"}]
    sample_diff = first_difference(base_samples, c_samples)
    event_diff = first_difference(base_observable, c_observable)

    base_ram_path = baseline / "capture-90-ash-contact-candidate.ram"
    c_ram_path = candidate / "capture-90-ash-contact-candidate.ram"
    if not base_ram_path.exists() and not c_ram_path.exists():
        base_captures = sorted(baseline.glob("capture-*.ram"))
        c_captures = sorted(candidate.glob("capture-*.ram"))
        if len(base_captures) == len(c_captures) == 1:
            base_ram_path, c_ram_path = base_captures[0], c_captures[0]
    actor_ram = []
    fighter_ram_difference_samples = []
    frame_cycle_differences = []
    if base_ram_path.exists() and c_ram_path.exists():
        base_ram, c_ram = base_ram_path.read_bytes(), c_ram_path.read_bytes()
        if len(base_ram) != 0x1000000 or len(c_ram) != 0x1000000:
            raise ValueError("expected full 16 MiB capture RAM images")
        actor_objects = base_samples[0]["players"]
        for player in actor_objects:
            address = player["object"]
            offset = address & 0xFFFFFF
            same = base_ram[offset:offset + 0x600] == c_ram[offset:offset + 0x600]
            actor_ram.append({"address": f"0x{address:08x}", "length": 0x600,
                              "equal": same, "capture": "fight_frame_90"})
        ram_capture_source = "full_ram_snapshot"
    else:
        base_sample_events = [event for event in load_sample_events(baseline) if event["kind"] == "sample"]
        c_sample_events = [event for event in load_sample_events(candidate) if event["kind"] == "sample"]
        if len(base_sample_events) != len(c_sample_events):
            raise ValueError("sample counts differ; cannot align per-frame actor RAM")
        per_player = {}
        for left, right in zip(base_sample_events, c_sample_events):
            frame = left.get("fight_frame")
            if frame != right.get("fight_frame"):
                raise ValueError("fight-frame samples differ; cannot align per-frame actor RAM")
            for side, (left_player, right_player) in enumerate(
                    zip(left["players"], right["players"]), start=1):
                left_path = baseline / f"sample-{frame}-p{side}.ram"
                right_path = candidate / f"sample-{frame}-p{side}.ram"
                if not left_path.exists() or not right_path.exists():
                    raise ValueError("missing per-frame fighter RAM capture")
                left_ram, right_ram = left_path.read_bytes(), right_path.read_bytes()
                if len(left_ram) != 0x600 or len(right_ram) != 0x600:
                    raise ValueError("expected 0x600-byte per-frame fighter RAM captures")
                key = (side,)
                record = per_player.setdefault(key, {"equal": True,
                    "compared_samples": 0, "different_samples": 0, "addresses": [],
                    "address_mismatch_samples": 0})
                # Pair by side, not by object address: a KO swaps the fighter object mid-run, and
                # keying on the address fragmented the comparison (174 of 300 frames) so the cell
                # could never be complete. The address is checked between the two runs instead,
                # which is the thing that must match.
                if left_player["object"] != right_player["object"]:
                    record["equal"] = False
                    record["address_mismatch_samples"] += 1
                    continue
                address = left_player["object"]
                if address not in record["addresses"]:
                    record["addresses"].append(address)
                record["compared_samples"] += 1
                if left_ram != right_ram:
                    record["equal"] = False
                    record["different_samples"] += 1
                    offsets = [f"0x{offset:x}" for offset, (a, b) in
                        enumerate(zip(left_ram, right_ram)) if a != b]
                    fighter_ram_difference_samples.append({"fight_frame": frame,
                        "player": side, "actor": f"0x{left_player['object']:08x}",
                        "different_bytes": len(offsets), "offsets": offsets[:32]})
        for (side,), record in sorted(per_player.items()):
            actor_ram.append({"player": side,
                "address": f"0x{record['addresses'][0]:08x}" if record["addresses"] else None,
                "length": 0x600, **record})
        ram_capture_source = "per_frame_fighter_ram"

    # Outer scenario samples and cycle dumps span the full match. UNI probe
    # events may intentionally cover only a bounded subset of those frames.
    outer_base_events = [json.loads(line) for line in
                         (baseline / "events.ndjson").read_text().splitlines()]
    outer_c_events = [json.loads(line) for line in
                      (candidate / "events.ndjson").read_text().splitlines()]
    outer_base_samples = [e for e in outer_base_events if e["kind"] == "sample"]
    outer_c_samples = [e for e in outer_c_events if e["kind"] == "sample"]
    if len(outer_base_samples) != len(outer_c_samples):
        raise ValueError("outer scenario sample counts differ")
    outer_sample_diff = first_difference(
        [normalized(e) for e in outer_base_samples],
        [normalized(e) for e in outer_c_samples])
    per_frame_ram_rows = {}
    all_frame_ram_present = True
    per_frame_ram_equal = True
    cycle_capture_frames = 0
    for left, right in zip(outer_base_samples, outer_c_samples):
        frame = left.get("fight_frame")
        if frame != right.get("fight_frame"):
            raise ValueError("outer fight-frame samples differ")
        left_cycles_path = baseline / f"sample-{frame}.cycles"
        right_cycles_path = candidate / f"sample-{frame}.cycles"
        if left_cycles_path.exists() and right_cycles_path.exists():
            cycle_capture_frames += 1
            left_cycles = int.from_bytes(left_cycles_path.read_bytes(), "little")
            right_cycles = int.from_bytes(right_cycles_path.read_bytes(), "little")
            if left_cycles != right_cycles:
                frame_cycle_differences.append({"fight_frame": frame,
                    "baseline": left_cycles, "manual_c": right_cycles,
                    "difference": right_cycles - left_cycles})
        for side, (left_player, right_player) in enumerate(
                zip(left["players"], right["players"]), start=1):
            left_path = baseline / f"sample-{frame}-p{side}.ram"
            right_path = candidate / f"sample-{frame}-p{side}.ram"
            left_present, right_present = left_path.exists(), right_path.exists()
            # A capture is missing only when that side had no actor (active_object() returned 0,
            # which is what makes versus.cpp skip the dump). Two missing captures are consistent
            # ONLY when both samples say there is no actor: accepting them otherwise would let a
            # deleted dump of a live fighter pass as complete coverage.
            if not left_present or not right_present:
                record = per_frame_ram_rows.setdefault((side,), {"equal": True,
                    "compared_samples": 0, "different_samples": 0, "addresses": [],
                    "address_mismatch_samples": 0, "absent_samples": 0})
                no_actor = left_player.get("object") == 0 and right_player.get("object") == 0
                if left_present != right_present or not no_actor:
                    record["equal"] = False
                    per_frame_ram_equal = False
                    record["absent_samples"] += 1
                continue
            left_ram, right_ram = left_path.read_bytes(), right_path.read_bytes()
            if len(left_ram) != 0x600 or len(right_ram) != 0x600:
                raise ValueError("expected 0x600-byte per-frame fighter RAM captures")
            record = per_frame_ram_rows.setdefault((side,), {"equal": True,
                "compared_samples": 0, "different_samples": 0, "addresses": [],
                "address_mismatch_samples": 0, "absent_samples": 0})
            if left_player["object"] != right_player["object"]:
                record["equal"] = False
                per_frame_ram_equal = False
                record["address_mismatch_samples"] += 1
                continue
            if left_player["object"] not in record["addresses"]:
                record["addresses"].append(left_player["object"])
            record["compared_samples"] += 1
            if left_ram != right_ram:
                record["equal"] = False
                record["different_samples"] += 1
                per_frame_ram_equal = False
                offsets = [f"0x{offset:x}" for offset, (a, b) in
                    enumerate(zip(left_ram, right_ram)) if a != b]
                fighter_ram_difference_samples.append({"fight_frame": frame,
                    "player": side, "actor": f"0x{left_player['object']:08x}",
                    "different_bytes": len(offsets), "offsets": offsets[:32]})
    per_frame_actor_ram = [{"player": side,
        "address": f"0x{record['addresses'][0]:08x}" if record["addresses"] else None,
        "length": 0x600, **record} for (side,), record in
        sorted(per_frame_ram_rows.items())]

    base_predicates = sum(e["kind"] == "distance_predicate" for e in base_events)
    c_predicates = sum(e["kind"] == "distance_predicate" for e in c_events)
    first_cycle_delta = None
    for left, right in zip((e for e in base_events if e["kind"] == "sample"),
                           (e for e in c_events if e["kind"] == "sample")):
        if left.get("cycles") != right.get("cycles"):
            first_cycle_delta = {"frame": left.get("frame"),
                                 "baseline": left.get("cycles"),
                                 "manual_c": right.get("cycles"),
                                 "difference": right.get("cycles", 0) - left.get("cycles", 0)}
            break

    pc_delta = None
    for kind in ("pending_action_write", "action_write"):
        left = [e for e in base_events if e["kind"] == kind]
        right = [e for e in c_events if e["kind"] == kind]
        for a, b in zip(left, right):
            if a.get("pc_context") != b.get("pc_context"):
                pc_delta = {"kind": kind, "frame": a.get("frame"),
                            "baseline": f"0x{a['pc_context']:08x}",
                            "manual_c": f"0x{b['pc_context']:08x}"}
                break
        if pc_delta:
            break

    gameplay_state_equivalent = (
        not sample_diff and not outer_sample_diff and not event_diff and
        per_frame_ram_equal and
        all(row["equal"] for row in actor_ram))
    timing_capture_complete = (
        len(outer_base_samples) > 0 and
        cycle_capture_frames == len(outer_base_samples))
    if not timing_capture_complete:
        timing_status = "incomplete" if cycle_capture_frames else "not_captured"
    elif frame_cycle_differences or first_cycle_delta:
        timing_status = "different"
    else:
        timing_status = "equivalent"

    result = {
        "unverified_observations": unverified_observations,
        "version": 1,
        "status": "pass" if gameplay_state_equivalent else "fail",
        "status_scope": "gameplay_state_and_observed_events",
        "gameplay_state_equivalent": gameplay_state_equivalent,
        "timing_status": timing_status,
        "strict_equivalent": gameplay_state_equivalent and timing_status == "equivalent",
        "function": {"address": function_addresses[0].lower(), "name": function_names[0]},
        "functions": [{"address": address.lower(), "name": name}
                      for name, address in zip(function_names, function_addresses)],
        "binary_sha256": base_scenario["binary_sha256"],
        "uni_sha256": uni_sha256,
        "source_identity": source_identity,
        "baseline": str(baseline),
        "manual_c_run": str(candidate),
        "manual_c_entry_seen": True,
        "manual_c_functions_entered": entered_functions,
        "manual_c_function_entry_counts": entered_function_counts,
        "omitted_instruction_observer_events": {
            "kinds": sorted(instrumentation_only),
            "baseline": sum(e["kind"] in instrumentation_only for e in base_events),
            "manual_c": sum(e["kind"] in instrumentation_only for e in c_events),
            "reason": "C bypasses guest-PC store hooks; corresponding gameplay state and fighter RAM are compared separately.",
        },
        "same_fight_setup": True,
        "initial_console_flash_sha256": flash_hashes[0],
        "sample_frames": len(base_samples),
        "sample_state_first_divergence": sample_diff,
        "full_match_sample_frames": len(outer_base_samples),
        "full_match_sample_state_first_divergence": outer_sample_diff,
        "observable_event_first_divergence": event_diff,
        "fighter_object_ram": actor_ram,
        "per_frame_fighter_ram": {
            "complete": len(outer_base_samples) > 0,
            "equal": per_frame_ram_equal,
            "frames": len(outer_base_samples),
            "actors": per_frame_actor_ram,
        },
        "cycle_capture_frames": cycle_capture_frames,
        "distance_predicate_events": {"baseline": base_predicates,
                                       "manual_c": c_predicates},
        "first_guest_cycle_difference": first_cycle_delta,
        "first_pc_context_difference": pc_delta,
        "counter_results": {
            "baseline": [(e["field"], e["old_value"], e.get("new_value", e.get("value")))
                         for e in base_events if e["kind"] == "combat_counter_write"],
            "manual_c": [(e["field"], e["old_value"], e.get("new_value", e.get("value")))
                         for e in c_events if e["kind"] == "combat_counter_write"],
        },
        "event_log_source": event_source,
        "event_kinds_compared": sorted({e["kind"] for e in base_events} |
                                        {e["kind"] for e in c_events}),
        "fighter_ram_capture_source": ram_capture_source,
        "fighter_ram_difference_samples": fighter_ram_difference_samples,
        "frame_cycle_difference_count": len(frame_cycle_differences),
        "frame_cycle_delta_min": min((row["difference"] for row in frame_cycle_differences),
                                      default=0),
        "frame_cycle_delta_max": max((row["difference"] for row in frame_cycle_differences),
                                      default=0),
        "frame_cycle_differences": frame_cycle_differences,
        "scope": ("Compares sampled player state and captured UNI-probe combat/action events. "
                  "Guest cycles and PC context are reported separately because the C call "
                  "does not execute the original SH-4 instructions. Full RAM outside player "
                  "objects and device state is not claimed equal."
                  if event_source == "uni-probe/events.ndjson"
                  else "Compares sampled player state and versus lifecycle/input events; "
                       "this run has no UNI-probe instruction or combat-counter events. "
                       "Full RAM outside player objects and device state is not claimed equal."),
    }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("manual_c_run", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--function", default="uni_normal_attack_is_far")
    parser.add_argument("--address", default="0x8c07ff10")
    args = parser.parse_args()
    result = compare(args.baseline, args.manual_c_run, args.function, args.address)
    args.out.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps({key: result[key] for key in
                      ("status", "sample_frames", "sample_state_first_divergence",
                       "observable_event_first_divergence", "fighter_object_ram",
                       "distance_predicate_events", "first_guest_cycle_difference",
                       "first_pc_context_difference", "counter_results")}, indent=2))
    return 0 if result["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
