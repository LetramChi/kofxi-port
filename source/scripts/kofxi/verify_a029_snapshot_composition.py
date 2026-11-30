#!/usr/bin/env python3
"""Compare semantic A029 on a complete frame snapshot, without partial fixtures.

This is a directed call on captured state, not a capture at a natural function
entry and not global CPU/IRQ equivalence. The C++ verifier defines trace filters.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
RESULT = re.compile(r"RESULT A029_CAPTURE actor=([0-9a-f]{8}) cursor=([0-9a-f]{8}) original_r0=([0-9a-f]{8}) lifted_r0=([0-9a-f]{8}) memory_mismatches=(\d+) original_accesses=(\d+) lifted_accesses=(\d+)")
BRIDGES = re.compile(r"RESULT A029_BRIDGES leaf_original=(\d+) pair_original=(\d+) distinct=(\d+)")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def evaluate_run(actor, result):
    values = RESULT.findall(result.stdout)
    bridges = BRIDGES.findall(result.stdout)
    ok = result.returncode == 0 and len(values) == len(bridges) == 1
    details = {}
    if ok:
        a, cursor, expected, actual, mismatches, original_count, candidate_count = values[0]
        leaf, pair, distinct = map(int, bridges[0])
        ok = (int(a, 16) == actor and cursor == "00000000" and expected == actual
              and int(mismatches) == 0 and int(original_count) == int(candidate_count) > 0 and leaf == pair == 0)
        details = dict(original_r0=expected, candidate_r0=actual, memory_mismatches=int(mismatches),
                       ordered_accesses=int(original_count), leaf_original_calls=leaf, pair_original_calls=pair,
                       remaining_bridge_targets_exercised=distinct)
    return dict(actor=hex(actor), passed=ok, returncode=result.returncode,
                stdout=result.stdout, stderr=result.stderr, **details)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--verifier", type=Path, required=True)
    parser.add_argument("--rom", type=Path, required=True)
    parser.add_argument("--frame", type=int)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    meta_path = args.capture / "session.json"
    meta = json.loads(meta_path.read_text(encoding="utf-8"))
    if meta.get("status") != "complete":
        raise ValueError("complete capture required")
    frame = args.frame if args.frame is not None else meta["max_frames"] - 1
    if not 0 <= frame < meta["max_frames"]:
        raise ValueError("frame outside capture")
    snapshot = args.capture / f"keyframe-{frame:010d}.ram"
    ram = snapshot.read_bytes()
    if len(ram) != 0x1000000:
        raise ValueError("snapshot must contain exactly 16 MiB RAM")
    rom = args.rom.read_bytes()
    if len(rom) != 0x800000 or hashlib.sha256(rom).hexdigest() != meta.get("rom_sha256", {}).get("ax3201p01.fmem1.dec"):
        raise ValueError("ROM differs from capture identity or size")
    manifest_path = ROOT / "docs/decomp/kofxi/function_manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))["functions"]
    code = []
    for address in (0x8c0991be, 0x8c079230, 0x8c0b1804, 0x8c0a3806):
        size = manifest[f"0x{address:08x}"]["body_size_bytes"]
        if not isinstance(size, int) or size <= 0:
            raise ValueError("missing measured body size")
        expected = rom[address - 0x8c00ff00:address - 0x8c00ff00 + size]
        actual = ram[address & 0xffffff:(address & 0xffffff) + size]
        if len(expected) != size or actual != expected:
            raise ValueError(f"snapshot code differs at {address:#x}")
        code.append(dict(address=f"0x{address:08x}", bytes=size, sha256=hashlib.sha256(actual).hexdigest()))
    events_path = args.capture / "events.ndjson"
    matches = []
    for line in events_path.open(encoding="utf-8"):
        row = json.loads(line)
        if row.get("kind") == "frame" and row.get("frame") == frame:
            matches.append(row)
    if len(matches) != 1:
        raise ValueError("frame metadata missing or duplicated")
    actors = sorted({row["object"] for row in matches[0]["actors"]})
    if not actors or any(not 0x8c000000 <= actor <= 0x8d000000 - 0x600 for actor in actors):
        raise ValueError("missing or invalid captured actors")
    env = {k: v for k, v in os.environ.items() if not k.startswith(("KOFXI_", "DREAM_"))}
    env.update(KOFXI_VERIFY_SEC4_A029_ONLY="1", KOFXI_VERIFY_SEC4_A029_DIRECT="1",
               KOFXI_VERIFY_SEC4_RAM=str(snapshot.resolve()))
    runs = []
    for actor in actors:
        env["KOFXI_VERIFY_A029_RAM_ACTOR"] = hex(actor)
        command = [str(args.verifier.resolve()), str(args.rom.resolve())]
        result = subprocess.run(command, env=env, text=True, encoding="utf-8", errors="replace", capture_output=True)
        runs.append(evaluate_run(actor, result))
        print(f"actor={actor:#x} passed={runs[-1]['passed']}", flush=True)
    report = dict(scope="Directed semantic A029 calls on complete frame RAM, not natural entry capture or CPU/IRQ/runtime acceptance.",
                  passed=all(run["passed"] for run in runs), frame=frame,
                  ram_sha256=digest(snapshot), rom_sha256=digest(args.rom),
                  source_session_sha256=digest(meta_path), source_events_sha256=digest(events_path),
                  verifier_sha256=digest(args.verifier), script_sha256=digest(Path(__file__)),
                  manifest_sha256=digest(manifest_path), code_identity=code,
                  ram_excluded_offsets=[[0xd000, 0xf000]],
                  trace_contract="reads offset>=0x110000; writes outside [0xD000,0xE000); no CPU registers/cycles/IRQ comparison",
                  runs=runs)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes((json.dumps(report, indent=2) + "\n").encode("utf-8"))
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
