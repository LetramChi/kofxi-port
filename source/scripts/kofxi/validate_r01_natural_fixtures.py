#!/usr/bin/env python3
"""Validate the four natural-entry RAM+Ctx fixtures of the R01 resource callsites.

The fixtures are produced by replaying the manual Arcade session
(`artifacts/arcade-runs/r01-manual-20261109-02`) with the UNI probe and
`KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT/…_CALLER`.  Each fixture is a 16 MiB
guest RAM image plus the `dream::sh4::Ctx` captured exactly at the callee
entry (0C6338 or 0A377A).  This script does not invent state and does not run
the game: it checks identity, entry bytes and the guard values that the same
run captured on return.

Usage:
    python3 scripts/kofxi/validate_r01_natural_fixtures.py \
        artifacts/r01-natural-fixtures-2026-11-10 \
        --rom decrypted/ax3201p01.fmem1.dec \
        --out docs/research/runtime/r01-natural-fixtures-2026-11-10.json
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]

# callersite -> (target, expected frame, expected SP+24, expected 0x08000000,
#                expected 0x02000000, expected actor+1500)
EXPECTED = {
    "a23fe": (0x8C0C6338, 7939, 0x48000109, True, False, "nonzero"),
    "a24c8": (0x8C0C6338, 7699, 0x4200030F, False, True, "nonzero"),
    "a24f8": (0x8C0C6338, 10289, 0x42000103, False, True, "zero"),
    "a24ee": (0x8C0A377A, 10289, 0x42000103, False, True, "zero"),
}


def digest(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_events(path: pathlib.Path) -> list[dict]:
    rows = []
    with path.open(encoding="utf-8") as handle:
        for line in handle:
            line = line.strip()
            if line:
                rows.append(json.loads(line))
    return rows


def validate_one(root: pathlib.Path, name: str, rom: bytes) -> dict:
    target, frame, sp24, guard08, guard02, actor1500 = EXPECTED[name]
    capture = root / name
    session_path = capture / "session.json"
    session = json.loads(session_path.read_text(encoding="utf-8"))
    if session.get("status") != "complete":
        raise ValueError(f"{name}: session is not complete")
    if session.get("uni_probe", {}).get("uni_sha256") != (
        "79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9"
    ):
        raise ValueError(f"{name}: unexpected UNI")
    if session.get("rom_sha256", {}).get("ax3201p01.fmem1.dec") != hashlib.sha256(rom).hexdigest():
        raise ValueError(f"{name}: ROM differs from session")

    events = read_events(capture / "uni-probe" / "events.ndjson")
    calls = [e for e in events if e.get("kind") == "guest_call" and e.get("snapshot")]
    returns = [e for e in events if e.get("kind") == "guest_call_return" and e.get("snapshot")]
    if len(calls) != 1:
        raise ValueError(f"{name}: expected exactly one entry snapshot, got {len(calls)}")
    if len(returns) != 1:
        raise ValueError(f"{name}: expected exactly one return metadata snapshot, got {len(returns)}")
    call, ret = calls[0], returns[0]
    if call["target"] != target:
        raise ValueError(f"{name}: target {call['target']:#x} != {target:#x}")
    if call["frame"] != frame:
        raise ValueError(f"{name}: entry frame {call['frame']} != {frame}")
    if ret["caller"] != call["caller"]:
        raise ValueError(f"{name}: return caller differs from entry caller")

    stem = call["snapshot"]
    ram_path = capture / "uni-probe" / f"{stem}.ram"
    ctx_path = capture / "uni-probe" / f"{stem}.cpu.bin"
    meta_path = capture / "uni-probe" / f"{stem}.json"
    for path in (ram_path, ctx_path, meta_path):
        if not path.is_file():
            raise ValueError(f"{name}: missing {path}")
    if ram_path.stat().st_size != 0x1000000:
        raise ValueError(f"{name}: RAM fixture is not 16 MiB")
    if ctx_path.stat().st_size == 0:
        raise ValueError(f"{name}: empty Ctx fixture")
    entry_meta = json.loads(meta_path.read_text(encoding="utf-8"))
    if entry_meta.get("target") != target or entry_meta.get("caller") != call["caller"]:
        raise ValueError(f"{name}: entry metadata does not match the event")

    ram = ram_path.read_bytes()
    rom_offset = target - 0x8C00FF00
    if rom_offset < 0 or rom_offset + 32 > len(rom):
        raise ValueError(f"{name}: target outside ROM")
    if ram[target & 0xFFFFFF : (target & 0xFFFFFF) + 32] != rom[rom_offset : rom_offset + 32]:
        raise ValueError(f"{name}: entry bytes differ from ROM")

    return_path = capture / "uni-probe" / f"{ret['snapshot']}.json"
    if not return_path.is_file():
        raise ValueError(f"{name}: missing return metadata {return_path}")
    ret_meta = json.loads(return_path.read_text(encoding="utf-8"))

    # Some macOS builds write the guard fields directly in the return JSON;
    # others (the f76979d9 build used for this capture) only write post_sp and
    # the return RAM.  In the latter case read the caller frame at the fixed
    # anchor 0x8C00EE00, not post_sp: retired arguments shift SP by 12 bytes.
    ret_ram_path = capture / "uni-probe" / f"{ret['snapshot']}.ram"
    guard_source = "metadata"
    if ret_meta.get("sp24") is None:
        if not ret_ram_path.is_file():
            raise ValueError(f"{name}: return metadata has no guards and no return RAM")
        if ret_ram_path.stat().st_size != 0x1000000:
            raise ValueError(f"{name}: return RAM is not 16 MiB")
        ret_ram = ret_ram_path.read_bytes()
        anchor = 0x8C00EE00
        read32 = lambda address: struct.unpack_from("<I", ret_ram, address & 0xFFFFFF)[0]
        observed = read32(anchor + 24)
        actor = read32(anchor + 132)
        observed_1500 = read32(actor + 1500)
        guard_source = "return-ram-anchor-8c00ee00"
    else:
        observed = ret_meta["sp24"]
        observed_1500 = ret_meta.get("actor_1500")
    if observed != sp24:
        raise ValueError(f"{name}: SP+24 {observed:#x} != {sp24:#x}")
    if bool(observed & 0x08000000) != guard08:
        raise ValueError(f"{name}: 0x08000000 guard mismatch")
    if bool(observed & 0x02000000) != guard02:
        raise ValueError(f"{name}: 0x02000000 guard mismatch")
    if actor1500 == "zero" and observed_1500 != 0:
        raise ValueError(f"{name}: expected SP+1500 == 0")
    if actor1500 == "nonzero" and observed_1500 in (0, None):
        raise ValueError(f"{name}: expected SP+1500 != 0")

    return {
        "name": name,
        "target": f"0x{target:08x}",
        "caller": f"0x{call['caller']:08x}",
        "entry_frame": call["frame"],
        "return_frame": ret["frame"],
        "entry_pr": f"0x{entry_meta['pr']:08x}",
        "entry_sp": f"0x{entry_meta['r'][15]:08x}",
        "entry_cycles": entry_meta["cycles"],
        "ram": str(ram_path),
        "ram_sha256": digest(ram_path),
        "ram_bytes": ram_path.stat().st_size,
        "ctx": str(ctx_path),
        "ctx_sha256": digest(ctx_path),
        "ctx_bytes": ctx_path.stat().st_size,
        "meta": str(meta_path),
        "meta_sha256": digest(meta_path),
        "return_meta": str(return_path),
        "return_meta_sha256": digest(return_path),
        "return_ram": str(ret_ram_path) if ret_ram_path.is_file() else None,
        "return_ram_sha256": digest(ret_ram_path) if ret_ram_path.is_file() else None,
        "guard_source": guard_source,
        "sp24": f"0x{observed:08x}",
        "guard_08000000": guard08,
        "guard_02000000": guard02,
        "actor_1500": observed_1500,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=pathlib.Path)
    parser.add_argument("--rom", type=pathlib.Path, default=ROOT / "decrypted/ax3201p01.fmem1.dec")
    parser.add_argument("--out", type=pathlib.Path, required=True)
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    if len(rom) != 0x800000:
        raise ValueError("ROM must be 8 MiB")
    fixtures = [validate_one(args.root, name, rom) for name in EXPECTED]
    report = {
        "scope": "Natural-entry RAM+Ctx fixtures for the four R01 resource callsites; not a C-vs-original differential and not runtime acceptance.",
        "source_session": "artifacts/arcade-runs/r01-manual-20261109-02",
        "rom": {"path": str(args.rom), "sha256": digest(args.rom)},
        "fixtures": fixtures,
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"PASS fixtures={len(fixtures)}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
