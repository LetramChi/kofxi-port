#!/usr/bin/env python3
"""Trace the indirect Section 10 handler calls in a live Gato session.

The breakpoints are placed immediately before the two ``jsr @r3`` sites in
the Section 10 reader.  At that point r3 is the effective handler address and
r4 is the input cursor.  The probe records the source bytes and does not write
memory or assign gameplay meaning to any handler.
"""
from __future__ import annotations

import argparse
import collections
import socket
import struct
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from gdb_client import GdbClient  # noqa: E402
from frame_wait import wait_frames  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402
from refill import refill_all  # noqa: E402


BASE = 0x8C196D3C
OTHER = 0x8C19978C
# The reader has two selector paths, each with two indirect calls.  The
# previous probe armed only the second call in each path and therefore missed
# the low-nibble handlers for records such as Gato's 0x4011 super extra.
CALLS = {
    0x8C08333E: "primary-call-0",
    0x8C08336A: "primary-call-1",
    0x8C0833C4: "secondary-call-0",
    0x8C08340A: "secondary-call-1",
}
HIGH_POINTS = {
    0x8C082408: "high-0x4000-helper",
    0x8C082528: "high-0x8000-helper",
    0x8C0C6338: "high-0x4000-consumer",
    0x8C0A2060: "high-0x8000-consumer",
}
TRANSFORM_POINTS = {
    0x8C084142: "transform-caller",
    0x8C0840FA: "transform-helper",
}
UNI_PATH = ROOT / "fs_extracted/0030_000D.UNI"
TABLE_LITERALS = (0x8C083350, 0x8C0833F0, 0x8C0833F4, 0x8C083448)


def source_label(source: int, records: dict[int, tuple[int, int, int, int]]) -> str:
    exact = records.get(source)
    if exact is not None:
        anim, seq, fid, xflags = exact
        return f"anim={anim} seq={seq} fid={fid} xflags=0x{xflags:04X}"
    # The reader cursor may already be past the xflags word.  Keep this
    # deliberately descriptive rather than guessing a record from proximity.
    for start, value in records.items():
        if start <= source < start + 18:
            anim, seq, fid, xflags = value
            return (f"near anim={anim} seq={seq} fid={fid} "
                    f"xflags=0x{xflags:04X} (+0x{source-start:X})")
    return "unmapped"


def dump_handler_tables(client: GdbClient) -> None:
    """Print table pointers/entries as observed in the live SH-4 address space."""
    print("handler tables (live memory):", flush=True)
    seen = set()
    for literal in TABLE_LITERALS:
        pointer = struct.unpack("<I", client.read_mem(literal, 4))[0]
        print(f"  literal=0x{literal:08X} table=0x{pointer:08X}", flush=True)
        if pointer in seen or not (0x8C000000 <= pointer < 0x90000000):
            continue
        seen.add(pointer)
        entries = []
        for index in range(16):
            entry_addr = pointer + index * 4
            handler = struct.unpack("<I", client.read_mem(entry_addr, 4))[0]
            prologue = client.read_mem(handler, 8).hex(" ") if \
                0x8C000000 <= handler < 0x90000000 else "invalid"
            entries.append(f"{index:X}:0x{handler:08X}[{prologue}]")
        print("    " + " ".join(entries), flush=True)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--button", default="BTN_NORTH")
    ap.add_argument("--motion", choices=("214214", "236236"), default="236236")
    ap.add_argument("--p1-x", type=int, default=820)
    ap.add_argument("--p2-x", type=int, default=1400)
    ap.add_argument("--seconds", type=float, default=4.0)
    ap.add_argument("--hits", type=int, default=80)
    ap.add_argument("--arm-delay", type=float, default=0.0,
                    help="segundos de juego sin breakpoints antes de armarlos")
    ap.add_argument("--wall-input", action="store_true",
                    help="usar el driver antiguo basado en reloj de pared")
    ap.add_argument("--probe-high", action="store_true",
                    help="armar breakpoints en helpers/drenajes de 0x4000/0x8000")
    ap.add_argument("--probe-transform", action="store_true",
                    help="observar caller/helper de transformación de coordenadas")
    args = ap.parse_args()

    uni = UNIFile.parse(UNI_PATH.read_bytes())
    client = GdbClient()
    pad = PadSeq("P1")
    armed = []
    try:
        client.interrupt()
        client.write_mem(BASE, struct.pack("<H", args.p1_x & 0xFFFF))
        client.write_mem(OTHER, struct.pack("<H", args.p2_x & 0xFFFF))
        refill_all(client)
        sec10 = locate_sections(client, UNI_PATH, BASE)[10][0]
        dump_handler_tables(client)
        records = {}
        for anim in parse_animation_table(uni.sections[10].data):
            for seq, record in enumerate(anim.records):
                if not record.extra:
                    continue
                start = sec10 + record.offset + 20 + 6 * record.hitbox_mask.bit_count()
                records[start] = (anim.anim_id, seq, record.frame_id, record.xflags)
        directions = (("DOWN", "DOWNRIGHT", "RIGHT") * 2
                      if args.motion == "236236" else
                      ("DOWN", "DOWNLEFT", "LEFT") * 2)

        if args.wall_input:
            def drive() -> None:
                time.sleep(0.20)
                for direction in directions:
                    pad.send(f"HAT:{direction}")
                    time.sleep(0.12)
                pad.send("HAT:LEFT")
                pad.send(f"{args.button}:1")
                time.sleep(0.16)
                pad.send(f"{args.button}:0")
                pad.send("HAT:NEUTRAL")

            import threading
            threading.Thread(target=drive, daemon=True).start()
            if args.arm_delay:
                client.cont()
                time.sleep(args.arm_delay)
                client.interrupt()
        else:
            # Prepare the motion while no handler breakpoints are installed.
            # Once the final direction has been sampled, the emulator is
            # stopped at a deterministic VBlank and the breakpoints can be
            # armed immediately before the button dispatch.
            wait_frames(client, 20)
            for direction in directions:
                pad.send(f"HAT:{direction}")
                wait_frames(client, 2)
            pad.send("HAT:RIGHT")
        breakpoint_points = list(CALLS)
        if args.probe_high:
            breakpoint_points += list(HIGH_POINTS)
        if args.probe_transform:
            breakpoint_points += list(TRANSFORM_POINTS)
        for addr in breakpoint_points:
            client.insert_breakpoint(addr)
            armed.append(addr)
        if not args.wall_input:
            pad.send(f"{args.button}:1")
        client.cont()
        deadline = time.monotonic() + args.seconds
        hits = 0
        unique = collections.Counter()
        while hits < args.hits and time.monotonic() < deadline:
            try:
                reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
            except (socket.timeout, TimeoutError):
                break
            if not reply.startswith("S"):
                print(f"stop inesperado: {reply!r}", flush=True)
                break
            regs = client.read_regs()
            pc = regs[16]
            hits += 1
            action = struct.unpack_from("<H", client.read_mem(BASE + 0xEC, 2))[0]
            if pc in CALLS:
                handler = regs[3]
                cursor = regs[4]
                source = client.read_mem(cursor, 12).hex(" ")
                label = source_label(cursor, records)
                key = (pc, handler, label, source)
                unique[key] += 1
                print(f"hit={hits:03d} action={action} site={CALLS[pc]} "
                      f"handler=0x{handler:08X} cursor=0x{cursor:08X} "
                      f"bytes={source} {label} r6=0x{regs[6]:08X}", flush=True)
            elif pc in HIGH_POINTS:
                key = (pc, HIGH_POINTS[pc], regs[4], regs[5])
                unique[key] += 1
                print(f"hit={hits:03d} action={action} site={HIGH_POINTS[pc]} "
                      f"r4=0x{regs[4]:08X} r5=0x{regs[5]:08X} "
                      f"r6=0x{regs[6]:08X} r7=0x{regs[7]:08X}", flush=True)
            else:
                key = (pc, TRANSFORM_POINTS[pc], regs[4], regs[5], regs[6])
                unique[key] += 1
                print(f"hit={hits:03d} action={action} site={TRANSFORM_POINTS[pc]} "
                      f"r4=0x{regs[4]:08X} r5=0x{regs[5]:08X} "
                      f"r6=0x{regs[6]:08X} r7=0x{regs[7]:08X}", flush=True)
            # A software breakpoint leaves the PC on the trapped call-site.
            # Continuing without stepping re-enters the same TRAPA forever
            # (which previously hid every other call-site).  Temporarily
            # remove only the breakpoint we just hit, execute the JSR, and
            # restore it before resuming the trace.
            hit_addr = pc
            if hit_addr in armed:
                client.remove_breakpoint(hit_addr)
                armed.remove(hit_addr)
                client.step()
                client.insert_breakpoint(hit_addr)
                armed.append(hit_addr)
            client.cont()
        if not args.wall_input:
            pad.send(f"{args.button}:0")
            pad.send("HAT:NEUTRAL")
        client.interrupt()
        print(f"dispatch_hits={hits} unique={len(unique)}", flush=True)
        for key, count in unique.most_common():
            pc = key[0]
            if pc in HIGH_POINTS:
                _, point, r4, r5 = key
                print(f"summary n={count:03d} site={point} "
                      f"r4=0x{r4:08X} r5=0x{r5:08X}", flush=True)
            elif pc in TRANSFORM_POINTS:
                _, point, r4, r5, r6 = key
                print(f"summary n={count:03d} site={point} "
                      f"r4=0x{r4:08X} r5=0x{r5:08X} r6=0x{r6:08X}", flush=True)
            else:
                _, handler, label, source = key
                print(f"summary n={count:03d} site=0x{pc:08X} "
                      f"handler=0x{handler:08X} bytes={source} {label}", flush=True)
    finally:
        for addr in armed:
            try:
                client.remove_breakpoint(addr)
            except Exception:
                pass
        try:
            client.cont()
        except Exception:
            pass
        pad.close()
        client.close()


if __name__ == "__main__":
    main()
