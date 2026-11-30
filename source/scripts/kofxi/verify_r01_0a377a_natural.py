#!/usr/bin/env python3
"""Run the natural-entry instruction-level differential for 0A377A.

`kofxi_verify_uni_parent_context` now has a `--natural <ram> <ctx>` mode that
runs the emitted reference (`a377a_original::fn_8c0a377a`) and the C ABI body
(`kofxi::call_descriptor_fighter_context`) from the captured RAM+Ctx and
compares the full Ctx, the 16 MiB of RAM and the ordered accesses (private
frame included).  This script locates the fixture snapshot, runs that mode and
also recomputes the one-read result directly from RAM as a cross-check.

The natural mode disables IRQ (`next_event = ~0`); the dispatcher's IRQ case is
a separate contract.  It is not a re-execution of the whole recording.

Usage:
    python3 scripts/kofxi/verify_r01_0a377a_natural.py \
      artifacts/r01-fixtures-2026-11-10/a24ee \
      --out docs/research/runtime/r01-0a377a-natural-2026-11-10.json
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import re
import struct
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
TARGET = 0x8C0A377A
TABLE = 0x8C27CC0C
RESULT = re.compile(
    r"RESULT NATURAL_0A377A ctx=(\d+) ram=(\d+) accesses=(\d+) guards=(\d+) "
    r"address=\S+ descriptor=([0-9a-f]+) cycles=(\d+) accesses_ordered=(\d+)"
)


def digest(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read32(ram: bytes, address: int) -> int:
    return struct.unpack_from("<I", ram, address & 0xFFFFFF)[0]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=pathlib.Path)
    parser.add_argument("--out", type=pathlib.Path, required=True)
    parser.add_argument("--verifier", type=pathlib.Path,
                        default=ROOT / "build/recomp-docker/kofxi_verify_uni_parent_context")
    parser.add_argument("--rom", type=pathlib.Path,
                        default=ROOT / "decrypted/ax3201p01.fmem1.dec")
    args = parser.parse_args()
    if not args.verifier.is_file():
        raise ValueError(f"missing verifier {args.verifier}; build the linux target")

    probe = args.capture / "uni-probe"
    calls = []
    returns = []
    for line in (probe / "events.ndjson").read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        event = json.loads(line)
        if event.get("kind") == "guest_call" and event.get("snapshot"):
            calls.append(event)
        elif event.get("kind") == "guest_call_return" and event.get("snapshot"):
            returns.append(event)
    if len(calls) != 1 or len(returns) != 1:
        raise ValueError("expected exactly one entry and one return snapshot")
    call, ret = calls[0], returns[0]
    if call["target"] != TARGET or ret["target"] != TARGET:
        raise ValueError("fixture is not for 0A377A")
    if call["frame"] != ret["frame"]:
        raise ValueError("entry and return frames differ")

    ram_path = probe / f"{call['snapshot']}.ram"
    ctx_path = probe / f"{call['snapshot']}.cpu.bin"
    entry_meta_path = probe / f"{call['snapshot']}.json"
    return_meta_path = probe / f"{ret['snapshot']}.json"
    for path in (ram_path, ctx_path, entry_meta_path, return_meta_path):
        if not path.is_file():
            raise ValueError(f"missing {path}")
    if ram_path.stat().st_size != 0x1000000:
        raise ValueError("entry RAM is not 16 MiB")
    entry = json.loads(entry_meta_path.read_text(encoding="utf-8"))
    returned = json.loads(return_meta_path.read_text(encoding="utf-8"))
    descriptor = entry["r"][4]
    bank = (descriptor & 12) >> 2
    slot = (descriptor & 48) >> 4
    address = TABLE + bank * 504 + slot * 4
    ram = ram_path.read_bytes()
    c_result = read32(ram, address)
    original_result = returned["post_r"][0]
    result_agrees = c_result == original_result

    run = subprocess.run(
        [str(args.verifier), str(args.rom), "--natural", str(ram_path), str(ctx_path)],
        text=True, encoding="utf-8", errors="replace", capture_output=True)
    match = RESULT.search(run.stdout)
    verifier_passed = run.returncode == 0 and match is not None
    row = {
        "site": "a24ee",
        "passed": verifier_passed and result_agrees,
        "returncode": run.returncode,
        "stdout": run.stdout.strip(),
        "stderr": run.stderr.strip(),
    }
    if match:
        row.update(ctx=int(match.group(1)), ram_equal=int(match.group(2)),
                   accesses=int(match.group(3)), guards=int(match.group(4)),
                   verifier_descriptor=f"0x{int(match.group(5), 16):08x}",
                   cycles=int(match.group(6)),
                   accesses_ordered=int(match.group(7)))

    passed = row["passed"] and row.get("ctx") == 1 and row.get("ram_equal") == 1 \
        and row.get("accesses") == 1 and row.get("guards") == 4
    report = {
        "scope": ("Natural-entry instruction-level differential for 0A377A: emitted reference "
                  "vs C ABI body over full Ctx, 16 MiB RAM and ordered accesses; IRQ disabled. "
                  "Not a whole-recording replay."),
        "capture": str(args.capture),
        "entry_frame": call["frame"],
        "descriptor": f"0x{descriptor:08x}",
        "bank": bank,
        "slot": slot,
        "table_address": f"0x{address:08x}",
        "c_result": f"0x{c_result:08x}",
        "original_result": f"0x{original_result:08x}",
        "result_agrees": result_agrees,
        "verifier": str(args.verifier),
        "verifier_sha256": digest(args.verifier),
        "rom": str(args.rom),
        "run": row,
        "passed": passed,
        "ram": str(ram_path),
        "ram_sha256": digest(ram_path),
        "ctx": str(ctx_path),
        "ctx_sha256": digest(ctx_path),
        "entry_meta": str(entry_meta_path),
        "entry_meta_sha256": digest(entry_meta_path),
        "return_meta": str(return_meta_path),
        "return_meta_sha256": digest(return_meta_path),
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(("PASS" if passed else "FAIL") +
          f" descriptor=0x{descriptor:08x} c=0x{c_result:08x} original=0x{original_result:08x} "
          f"ctx={row.get('ctx')} ram={row.get('ram_equal')} accesses={row.get('accesses')} "
          f"guards={row.get('guards')} ordered={row.get('accesses_ordered')}")
    return 0 if passed else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
