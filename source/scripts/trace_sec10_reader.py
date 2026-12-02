#!/usr/bin/env python3
"""Trace the confirmed SH-4 Section 10 reader and map its source pointers.

Breakpoint 0x8C08304C is the ``mov.w @r0,r0`` that consumes the final u16 of
the decoded record.  At the breakpoint, r0 is still the live source address.
This avoids the noisy read-watchpoint implementation and lets us map actual
runtime consumption back to file offsets/animation records.
"""
from __future__ import annotations

import argparse
import socket
import sys
import time
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402

READER_PC = 0x8C08304C


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("uni", type=Path)
    ap.add_argument("player_base", type=lambda s: int(s, 0))
    ap.add_argument("--seconds", type=float, default=10.0)
    ap.add_argument("--hits", type=int, default=300)
    args = ap.parse_args()

    uni = UNIFile.parse(args.uni.read_bytes())
    animations = parse_animation_table(uni.sections[10].data)
    by_final_field = {
        record.offset + 18: (anim.anim_id, seq, record)
        for anim in animations for seq, record in enumerate(anim.records)
    }

    client = GdbClient()
    armed = False
    try:
        client.interrupt()
        sec10_lo, sec10_hi = locate_sections(
            client, args.uni, args.player_base)[10]
        client.insert_breakpoint(READER_PC)
        armed = True
        client.cont()

        deadline = time.monotonic() + args.seconds
        seen = Counter()
        total = in_section = exact = 0
        while total < args.hits and time.monotonic() < deadline:
            try:
                reply = client.wait_stop(
                    timeout=max(0.05, deadline - time.monotonic()))
            except (socket.timeout, TimeoutError):
                break
            if not reply.startswith("S"):
                break
            regs = client.read_regs()
            source = regs[0]
            total += 1
            if sec10_lo <= source < sec10_hi:
                in_section += 1
                file_off = source - sec10_lo
                mapped = by_final_field.get(file_off)
                if mapped:
                    exact += 1
                    anim_id, seq, record = mapped
                    seen[(anim_id, seq, record.xflags, len(record.extra))] += 1
                else:
                    seen[("unmapped", file_off, 0, 0)] += 1
            client.step()
            client.cont()

        client.interrupt()
        print(f"Sec10=0x{sec10_lo:08X}-0x{sec10_hi:08X} "
              f"stops={total} in_section={in_section} exact_records={exact}")
        print("count anim seq xflags extra_len")
        for key, count in seen.most_common():
            anim_id, seq, xflags, extra_len = key
            if anim_id == "unmapped":
                print(f"{count:5d} unmapped file_off=0x{seq:X}")
            else:
                print(f"{count:5d} {anim_id:4d} {seq:3d} "
                      f"0x{xflags:04X} {extra_len:3d}")
    finally:
        if armed:
            try:
                client.remove_breakpoint(READER_PC)
            except Exception as exc:
                print(f"warning quitando breakpoint: {exc}")
        client.cont()
        client.close()


if __name__ == "__main__":
    main()
