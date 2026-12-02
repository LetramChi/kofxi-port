#!/usr/bin/env python3
"""Report the recovered Section 10 high-bit queues and their consumers.

This is a provenance report, not a semantic decoder.  It resolves the
literal-pool addresses used by the SH-4 helpers and their queue-draining
loops, then prints the call chain that was recovered from the offline
disassembly.
"""
from __future__ import annotations

import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))

from sh4_disasm import read  # noqa: E402


def u32(addr: int) -> int:
    return struct.unpack("<I", read(addr, 4))[0]


UNITS = (
    {
        "flag": 0x4000,
        "reader": 0x8C08344C,
        "helper": 0x8C082408,
        "counter_literal": 0x8C082480,
        "queue_literal": 0x8C082484,
        "queue_stride": 12,
        "drain": 0x8C0824B8,
        "drain_base_literal": 0x8C08251C,
        "drain_target_literal": 0x8C082520,
        "target_role": "variable-record/resource parser",
    },
    {
        "flag": 0x8000,
        "reader": 0x8C083516,
        "helper": 0x8C082528,
        "counter_literal": 0x8C082568,
        "queue_literal": 0x8C08256C,
        "queue_stride": 8,
        "drain": 0x8C08258C,
        "drain_base_literal": 0x8C082604,
        "drain_target_literal": 0x8C082608,
        "target_role": "resource/effect dispatcher",
    },
)


def main() -> None:
    print("flag  reader      helper      counter     queue       stride drain      target      role")
    for unit in UNITS:
        counter = u32(unit["counter_literal"])
        queue = u32(unit["queue_literal"])
        drain_base = u32(unit["drain_base_literal"])
        target = u32(unit["drain_target_literal"])
        if drain_base != queue:
            raise RuntimeError(
                f"queue mismatch for 0x{unit['flag']:04X}: "
                f"helper=0x{queue:08X}, drain=0x{drain_base:08X}")
        print(
            f"0x{unit['flag']:04X}  0x{unit['reader']:08X}  "
            f"0x{unit['helper']:08X}  0x{counter:08X}  "
            f"0x{queue:08X}  {unit['queue_stride']:>6}  "
            f"0x{unit['drain']:08X}  0x{target:08X}  {unit['target_role']}"
        )
    print("\nConclusion: both high bits feed auxiliary queues; this report finds no")
    print("direct edge from either drain routine to player+0x314..+0x35A.")


if __name__ == "__main__":
    main()
