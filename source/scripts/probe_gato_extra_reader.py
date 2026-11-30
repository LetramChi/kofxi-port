#!/usr/bin/env python3
"""Watch the runtime reader consume Gato's 0x8034 record.

The probe is intentionally narrower than a frame sampler: it watches the
extra bytes of anim 144/seq 5 (the action-197 candidate) and reports the
instruction/registers that access them.  A read proves consumption, not
gameplay meaning.
"""
from __future__ import annotations

import argparse
import socket
import struct
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402
from refill import refill_all  # noqa: E402


BASE = 0x8C196D3C
OTHER = 0x8C19978C
DEFAULT_UNI = ROOT / "fs_extracted/0030_000D.UNI"
READER_PC = 0x8C08304C
CALLS = {
    0x8C08333E: "primary-call-0",
    0x8C08336A: "primary-call-1",
    0x8C0833C4: "secondary-call-0",
    0x8C08340A: "secondary-call-1",
}


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--button", default="BTN_WEST")
    ap.add_argument("--motion", choices=("214214", "236236", "backdash", "button", "jump", "sans-coulottes", "sequence-236236"), default="214214")
    ap.add_argument("--uni", type=Path, default=DEFAULT_UNI,
                    help="UNI del personaje que corresponde al savestate")
    ap.add_argument("--anim-id", type=int, default=144)
    ap.add_argument("--seq", type=int, default=5)
    ap.add_argument("--expected-xflags", type=lambda s: int(s, 0),
                    default=0x8034)
    ap.add_argument("--p1-x", type=int, default=820)
    ap.add_argument("--p2-x", type=int, default=1400)
    ap.add_argument("--seconds", type=float, default=4.0)
    ap.add_argument("--hits", type=int, default=30)
    ap.add_argument("--exact-read", action="store_true",
                    help="usar read-watch filtrado al xflags del record objetivo")
    ap.add_argument("--trace-handlers", action="store_true",
                    help="tras el read-watch exacto, capturar call-sites de handlers")
    args = ap.parse_args()

    uni_path = args.uni.resolve()
    uni = UNIFile.parse(uni_path.read_bytes())
    anim = {a.anim_id: a for a in parse_animation_table(
        uni.sections[10].data)}[args.anim_id]
    record = anim.records[args.seq]
    if record.xflags != args.expected_xflags:
        raise RuntimeError(f"registro inesperado: 0x{record.xflags:04X}")

    client = GdbClient()
    pad = PadSeq("P1")
    breakpoint_armed = False
    handler_breakpoints = []
    try:
        client.interrupt()
        client.write_mem(BASE, struct.pack("<H", args.p1_x & 0xFFFF))
        client.write_mem(OTHER, struct.pack("<H", args.p2_x & 0xFFFF))
        refill_all(client)
        sections = locate_sections(client, uni_path, BASE)
        sec10_base = sections[10][0]
        extra_addr = sec10_base + record.offset + 20 + \
            6 * record.hitbox_mask.bit_count()
        print(f"target anim={args.anim_id} seq={args.seq} fid={record.frame_id} "
              f"xflags=0x{record.xflags:04X} extra={record.extra.hex(' ')}")
        print(f"sec10=0x{sec10_base:08X} extra_addr=0x{extra_addr:08X}")
        if client.read_mem(extra_addr, len(record.extra)) != record.extra:
            raise RuntimeError("extra en RAM no coincide con el UNI")
        record_field_addr = sec10_base + record.offset + 18
        source_map = {
            sec10_base + r.offset + 18: (a.anim_id, i, r.frame_id,
                                         r.xflags, len(r.extra))
            for a in parse_animation_table(uni.sections[10].data)
            for i, r in enumerate(a.records)
        }
        if args.exact_read:
            client.insert_read_watch(record_field_addr, 2, pc_filter=READER_PC)
            breakpoint_armed = "read"
        else:
            client.insert_breakpoint(READER_PC)
            breakpoint_armed = "breakpoint"

        def drive() -> None:
            time.sleep(0.20)
            if args.motion == "sans-coulottes":
                # Ash activates Sans-Culottes with the four attack buttons
                # held together. Keep the watchpoint armed before this state
                # change, then request Germinal with the caller-selected E.
                buttons = ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST")
                for button in buttons:
                    pad.send(f"{button}:1")
                time.sleep(0.18)
                for button in buttons:
                    pad.send(f"{button}:0")
                time.sleep(0.35)
                directions = ("DOWN", "DOWNRIGHT", "RIGHT",
                              "DOWN", "DOWNRIGHT", "RIGHT")
            elif args.motion == "sequence-236236":
                # Experimental sequential A -> B -> C -> D followed by a
                # QCFx2. This reader is Gato-specific; do not label this as
                # an Ash-only Sans-Culottes test.
                for button in ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"):
                    pad.send(f"{button}:1")
                    time.sleep(0.06)
                    pad.send(f"{button}:0")
                    time.sleep(0.06)
                time.sleep(0.30)
                directions = ("DOWN", "DOWNRIGHT", "RIGHT",
                              "DOWN", "DOWNRIGHT", "RIGHT")
            elif args.motion in ("214214", "236236"):
                if args.motion == "236236":
                    directions = ("DOWN", "DOWNRIGHT", "RIGHT",
                                  "DOWN", "DOWNRIGHT", "RIGHT")
                else:
                    directions = ("DOWN", "DOWNLEFT", "LEFT",
                                  "DOWN", "DOWNLEFT", "LEFT")
            elif args.motion == "jump":
                # Keep UP long enough to enter the airborne action (11 for
                # normal jump, 20 for high jump in Ash). The target record
                # is watched without requiring an attack button.
                pad.send("HAT:UP")
                time.sleep(0.55)
                pad.send("HAT:NEUTRAL")
                time.sleep(0.35)
                return
            elif args.motion == "button":
                # Isolate a standing normal. The caller chooses the button;
                # this is useful for records shared by a normal action.
                pad.send("HAT:NEUTRAL")
                pad.send(f"{args.button}:1")
                time.sleep(0.16)
                pad.send(f"{args.button}:0")
                return
            else:
                directions = ("LEFT", "NEUTRAL", "LEFT")
            for direction in directions:
                pad.send(f"HAT:{direction}")
                # Cerca de 2 frames por dirección; el spawn overhead de
                # pad.py ya no existe, pero el state necesita ver cada
                # dirección durante tiempo de juego real.
                time.sleep(0.12)
            pad.send("HAT:LEFT" if args.motion in ("214214", "sequence-236236", "sans-coulottes")
                     else "HAT:NEUTRAL")
            pad.send(f"{args.button}:1")
            time.sleep(0.16)
            pad.send(f"{args.button}:0")
            pad.send("HAT:NEUTRAL")

        threading.Thread(target=drive, daemon=True).start()
        client.cont()
        deadline = time.monotonic() + args.seconds
        hits = 0
        target_hits = 0
        while hits < args.hits and time.monotonic() < deadline:
            try:
                reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
            except (socket.timeout, TimeoutError):
                break
            if not reply.startswith("S"):
                print(f"stop inesperado: {reply!r}")
                break
            regs = client.read_regs()
            hits += 1
            source = regs[0]
            target = source == record_field_addr
            if target:
                target_hits += 1
            pc = regs[16]
            if pc in CALLS:
                print(f"hit={hits:02d} pc=0x{pc:08X} site={CALLS[pc]} "
                      f"handler=0x{regs[3]:08X} cursor=0x{regs[4]:08X} "
                      f"bytes={client.read_mem(regs[4], 12).hex(' ')} "
                      f"r6=0x{regs[6]:08X}", flush=True)
            else:
                print(f"hit={hits:02d} pc=0x{pc:08X} "
                      f"source=0x{source:08X} mapped={source_map.get(source)} "
                      f"target={target} "
                      f"r0=0x{regs[0]:08X} r1=0x{regs[1]:08X} "
                      f"r2=0x{regs[2]:08X} r3=0x{regs[3]:08X} "
                      f"r4=0x{regs[4]:08X} r5=0x{regs[5]:08X}", flush=True)
            if (args.trace_handlers and args.exact_read and target and
                    not handler_breakpoints):
                client.remove_read_watch(record_field_addr, 2)
                breakpoint_armed = False
                for addr in CALLS:
                    client.insert_breakpoint(addr)
                    handler_breakpoints.append(addr)
                print("handler call-sites armados tras read-watch exacto", flush=True)
            # Both modes stop before the reader instruction has completed;
            # step once with the watch/breakpoint still installed.  The
            # filtered read-watch cannot retrigger on the following PC.
            if pc in handler_breakpoints:
                client.remove_breakpoint(pc)
                handler_breakpoints.remove(pc)
                client.step()
                client.insert_breakpoint(pc)
                handler_breakpoints.append(pc)
            else:
                client.step()
            client.cont()
        client.interrupt()
        print(f"reader_hits={hits} target_record_hits={target_hits}")
    finally:
        if breakpoint_armed == "breakpoint":
            try:
                client.remove_breakpoint(READER_PC)
            except Exception as exc:
                print(f"warning quitando breakpoint: {exc}")
        elif breakpoint_armed == "read":
            try:
                client.remove_read_watch(record_field_addr, 2)
            except Exception as exc:
                print(f"warning quitando read-watch: {exc}")
        for addr in handler_breakpoints:
            try:
                client.remove_breakpoint(addr)
            except Exception as exc:
                print(f"warning quitando handler breakpoint: {exc}")
        try:
            client.cont()
        except Exception:
            pass
        pad.close()
        client.close()


if __name__ == "__main__":
    main()
