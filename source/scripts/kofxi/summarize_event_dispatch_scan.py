"""Retain bounded original-instruction event-dispatch probes, not C acceptance."""
import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import re


def parse_scan(path):
    raw = path.read_bytes()
    text = raw.decode("utf-8-sig")
    rows = []
    summary = None
    for line in text.splitlines():
        if line.startswith("PROBE "):
            payload, _, error = line.partition(" error=")
            fields = dict(re.findall(r"(\w+)=([^\s]*)", payload))
            if fields["outcome"] not in {"success", "reject", "limit", "fault"}:
                raise ValueError("unknown probe outcome")
            for key in ("descriptor", "r0", "pc", "indirect", "context_after", "first_fault", "fpscr"):
                if key in fields:
                    fields[key] = "0x" + fields[key]
            for key in ("instructions", "frame_bytes", "writes", "outside_stack", "faults", "device_accesses", "loop_entries", "fmacs"):
                if key in fields:
                    fields[key] = int(fields[key])
            fields["callees"] = ["0x" + x for x in fields["callees"].split(",") if x]
            if error:
                fields["error"] = error
            if fields["outcome"] in {"success", "reject"} and (fields["faults"] or error):
                raise ValueError("clean return cannot carry faults/errors")
            rows.append(fields)
        elif line.startswith("SCAN "):
            summary = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)}
    if summary is None or len(rows) != summary["probes"]:
        raise ValueError("missing/incomplete scan summary")
    if len({row["descriptor"] for row in rows}) != len(rows):
        raise ValueError("duplicate descriptor")
    counts = Counter(row["outcome"] for row in rows)
    for key, outcome in (("success", "success"), ("rejected", "reject"), ("limited", "limit"), ("faulted", "fault")):
        if counts[outcome] != summary[key]:
            raise ValueError("outcome count mismatch: " + key)
    types = defaultdict(Counter)
    for row in rows:
        types[str((int(row["descriptor"], 16) >> 8) & 15)][row["outcome"]] += 1
    return {"path": path.as_posix(), "sha256": hashlib.sha256(raw).hexdigest(),
            "summary": summary, "by_type": dict(types), "probes": rows}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bare", type=Path, nargs="?")
    parser.add_argument("system", type=Path, nargs="?")
    parser.add_argument("--g2", type=Path)
    parser.add_argument("--holly", type=Path)
    parser.add_argument("--holly-long", type=Path)
    parser.add_argument("--holly-full", type=Path)
    parser.add_argument("--snapshot", type=Path, required=True)
    parser.add_argument("--generated-source", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if bool(args.bare) != bool(args.system):
        parser.error("bare and system must be supplied together")
    if not any((args.bare, args.g2, args.holly, args.holly_long, args.holly_full)):
        parser.error("at least one scan profile is required")
    identity = lambda path: {"path": path.as_posix(), "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
    report = {"schema_version": 1, "snapshot": identity(args.snapshot),
              "generated_source": identity(args.generated_source),
              **({"bare": parse_scan(args.bare), "system": parse_scan(args.system)} if args.bare else {}),
              "scope": {"original_instructions_only": True, "initial_gate_opened": True,
                        "synthetic_CPU_descriptor_and_context": True, "System_devices_in_reset_not_captured": True,
                        "step_call_limit": 100000, "scan_types": list(range(8)), "scan_low_bytes": [0, 31],
                        "nonreject_return_is_not_proof_of_object_publication": True,
                        "no_C_dispatcher_comparison_or_natural_acceptance": True,
                        "same_runtime_not_independent_CPU": True}}
    if args.g2:
        report["system_g2"] = parse_scan(args.g2)
    for kind, path in (("system_holly", args.holly), ("system_holly_long", args.holly_long), ("system_holly_full", args.holly_full)):
        if path:
            report[kind] = parse_scan(path)
    kinds = [kind for kind in ("bare", "system", "system_g2", "system_holly", "system_holly_long", "system_holly_full") if kind in report]
    expected = {(kind << 8) | low for kind in range(8) for low in range(32)}
    for kind in kinds:
        if {int(row["descriptor"], 16) for row in report[kind]["probes"]} != expected:
            raise ValueError("scope requires exactly types0..7/indices0..31")
        profile = report[kind]["summary"]
        if (profile.get("core_System_reset_devices") != int(kind != "bare") or
            profile.get("real_G2_reset") != int(kind not in ("bare", "system")) or
            profile.get("real_Holly_PVR_DMAC_reset", 0) != int(kind.startswith("system_holly"))):
            raise ValueError("scan environment label mismatch")
        expected_limit = 5000000 if kind.endswith("_full") else 1000000 if kind.endswith("_long") else 100000
        if profile.get("step_call_limit", 100000) != expected_limit:
            raise ValueError("scan step limit mismatch")
    if args.holly_long or args.holly_full:
        report["scope"]["step_call_limit"] = None
        report["scope"]["step_call_limits_by_profile"] = {kind: report[kind]["summary"].get("step_call_limit", 100000) for kind in kinds}
    args.out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(json.dumps({kind: report[kind]["summary"] for kind in kinds}, indent=2))


if __name__ == "__main__":
    main()
