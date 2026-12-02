#!/usr/bin/env python3
"""Enumerate the three UNI ROM dispatch tables and cross them with a call trace.

The Sec10 record decoder indexes handler tables stored right after the record
stream. Three consecutive 16-slot pointer tables exist in the original ROM:

    0x8C12A7E0  extras   (uni_decode_animation, by xflags nibble)
    0x8C12A820  extras'  (0x8C08A000, by 2-bit record fields)
    0x8C12A850  primary  (descriptors, by slot+0x18 / type)

`analyze_uni_dispatch_coverage.py` only reads the first and third, so it labels
shared bodies with whichever table it knows and can over-attribute a call that
actually went through 0x8C12A820. This reader lists all three, their aliases and
which destinations a calls-only trace (`KOFXI_UNI_CALLS_ONLY`) observed. The
trace only records the addresses selected by `KOFXI_UNI_TRACE_CALLS`, so a
destination absent from that selection reads as zero regardless of reality; the
report keeps that limit explicit. READ-ONLY: it never writes to the ROM.

Uso:
    python3 scripts/enumerate_uni_dispatch_tables.py --rom decrypted/ax3201p01.fmem1.dec \
        --trace artifacts/arcade-runs/uni-full-tables-call-coverage-01/uni-probe/events.ndjson \
        --out artifacts/r03-dispatch-tables-2026-10-28.json
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import struct
import sys

ROM_SHA256 = "6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657"
PROGRAM_BASE = 0x8C00FF00  # file offset of the mapped program image
TABLES = (
    ("extras", 0x8C12A7E0),
    ("extras_alt", 0x8C12A820),
    ("primary", 0x8C12A850),
)


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_tables(rom: bytes) -> dict:
    tables = {}
    for name, address in TABLES:
        offset = address - PROGRAM_BASE
        slots = struct.unpack_from("<16I", rom, offset)
        tables[name] = dict(address=address, slots=list(slots))
    return tables


def read_trace(trace: Path) -> dict:
    calls = Counter()
    callers = defaultdict(Counter)
    r6 = defaultdict(Counter)
    frames = {}
    with trace.open(encoding="utf-8") as stream:
        header = json.loads(next(stream))
        for line in stream:
            row = json.loads(line)
            if row.get("kind") != "guest_call":
                continue
            target = row["target"]
            calls[target] += 1
            callers[target][row["caller"]] += 1
            r6[target][row["r6"] & 0xFF] += 1
            span = frames.setdefault(target, [row["frame"], row["frame"]])
            span[1] = row["frame"]
    return dict(header=header, calls=calls, callers=callers, r6=r6, frames=frames)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, required=True)
    parser.add_argument("--trace", type=Path)
    parser.add_argument(
        "--session",
        type=Path,
        help="session.json of the trace; supplies KOFXI_UNI_TRACE_CALLS so the "
        "reader can tell an uninstrumented destination from an unreached one",
    )
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()

    rom = args.rom.read_bytes()
    rom_sha = digest(args.rom)
    if rom_sha != ROM_SHA256:
        print(f"warning: ROM sha256 {rom_sha} differs from the census base", file=sys.stderr)
    tables = read_tables(rom)

    memberships = defaultdict(list)
    for name, table in tables.items():
        for slot, target in enumerate(table["slots"]):
            memberships[target].append(dict(table=name, slot=slot))

    trace = read_trace(args.trace) if args.trace else None
    selected = set()
    if args.session:
        meta = json.loads(args.session.read_text())
        env = (meta.get("instrumentation_environment") or {}).get("KOFXI_UNI_TRACE_CALLS", "")
        selected = {int(x, 16) for x in env.split(",") if x}

    destinations = []
    for target in sorted(memberships):
        row = dict(address=target, memberships=memberships[target])
        if trace is not None:
            row["observed_calls"] = trace["calls"].get(target, 0)
            row["observed_callers"] = {
                hex(k): v for k, v in trace["callers"].get(target, Counter()).most_common()
            }
            row["observed_r6"] = {
                hex(k): v for k, v in sorted(trace["r6"].get(target, Counter()).items())
            }
            row["observed_first_last_frame"] = trace["frames"].get(target)
            row["instrumented"] = target in selected if selected else None
        destinations.append(row)

    report = dict(
        rom=args.rom.name,
        rom_sha256=rom_sha,
        trace=str(args.trace) if args.trace else None,
        trace_sha256=digest(args.trace) if args.trace else None,
        trace_scope=trace["header"].get("scope") if trace else None,
        instrumentation_targets=sorted(hex(x) for x in selected),
        table_order=[dict(name=n, address=a) for n, a in TABLES],
        tables={n: dict(address=hex(t["address"]), slots=[hex(s) for s in t["slots"]])
                for n, t in tables.items()},
        unique_destination_count=len(destinations),
        destinations=destinations,
        limits=(
            "Observed calls are only those addressed by the trace selection. A "
            "destination outside KOFXI_UNI_TRACE_CALLS reads zero because it was "
            "not instrumented, not because it was unreached. Calls are grouped by "
            "target address, so a body shared by several tables is counted once "
            "and the table attributed to it must be checked against the caller."
        ),
    )
    text = json.dumps(report, indent=2) + "\n"
    if args.out:
        args.out.write_text(text, encoding="utf-8")
    print(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
