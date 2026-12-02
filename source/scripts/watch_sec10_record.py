#!/usr/bin/env python3
"""Watch reads of one parsed Section 10 record in live Flycast RAM.

The file-derived record offset is checked byte-for-byte against the active
RAM copy before arming the watchpoint.  This makes the resulting PC useful
for cross-referencing the SH-4 disassembly without relying on boot-specific
addresses.
"""
from __future__ import annotations

import argparse
import socket
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("uni", type=Path)
    ap.add_argument("player_base", type=lambda s: int(s, 0))
    ap.add_argument("anim_id", type=int)
    ap.add_argument("seq", type=int)
    ap.add_argument("--field", type=lambda s: int(s, 0), default=18,
                    help="byte offset inside the 20-byte record (default: xflags)")
    ap.add_argument("--length", type=int, default=2)
    ap.add_argument("--seconds", type=float, default=8.0)
    ap.add_argument("--hits", type=int, default=20)
    ap.add_argument("--pc-filter", type=lambda s: int(s, 0),
                    default=0x8C08304C,
                    help="exact SH-4 instruction PC allowed to trigger")
    args = ap.parse_args()

    uni = UNIFile.parse(args.uni.read_bytes())
    animations = {a.anim_id: a for a in
                  parse_animation_table(uni.sections[10].data)}
    anim = animations[args.anim_id]
    record = anim.records[args.seq]

    client = GdbClient()
    watch_addr = None
    try:
        client.interrupt()
        sections = locate_sections(client, args.uni, args.player_base)
        sec10_base = sections[10][0]
        record_addr = sec10_base + record.offset
        file_bytes = uni.sections[10].data[record.offset:record.offset + 20]
        ram_bytes = client.read_mem(record_addr, 20)
        print(f"Sec10=0x{sec10_base:08X} anim={args.anim_id} seq={args.seq} "
              f"record_file_off=0x{record.offset:X} ram=0x{record_addr:08X}")
        print(f"file={file_bytes.hex(' ')}")
        print(f"ram ={ram_bytes.hex(' ')}")
        if file_bytes != ram_bytes:
            raise RuntimeError("el registro en RAM no coincide con el .UNI")

        watch_addr = record_addr + args.field
        client.insert_read_watch(watch_addr, args.length, args.pc_filter)
        print(f"watch read 0x{watch_addr:08X}+{args.length} armado "
              f"pc_filter=0x{args.pc_filter:08X}")
        client.cont()

        deadline = time.monotonic() + args.seconds
        pcs = []
        while len(pcs) < args.hits and time.monotonic() < deadline:
            try:
                reply = client.wait_stop(
                    timeout=max(0.05, deadline - time.monotonic()))
            except (socket.timeout, TimeoutError):
                break
            if not reply.startswith("S"):
                print(f"stop inesperado: {reply!r}")
                break
            regs = client.read_regs()
            pc = regs[16]
            pcs.append(pc)
            print(f"hit={len(pcs):02d} pc=0x{pc:08X} "
                  f"r0=0x{regs[0]:08X} r4=0x{regs[4]:08X} "
                  f"r5=0x{regs[5]:08X} r6=0x{regs[6]:08X} "
                  f"r7=0x{regs[7]:08X} pr=0x{regs[17]:08X}")
            client.step()
            client.cont()

        client.interrupt()
        print("PCs:", ", ".join(f"0x{pc:08X}" for pc in sorted(set(pcs)))
              or "sin hits")
    finally:
        if watch_addr is not None:
            try:
                client.remove_read_watch(watch_addr, args.length)
            except Exception as exc:
                print(f"warning quitando watchpoint: {exc}")
        client.cont()
        client.close()


if __name__ == "__main__":
    main()
