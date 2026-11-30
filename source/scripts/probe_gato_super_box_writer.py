#!/usr/bin/env python3
"""Trace the runtime box writer while Gato performs a real super.

This probe watches P1+0x318 (slot 0 boxID), but accepts a sample only when
the action is Gato's 204/205.  It records the writer registers and the box
slot after executing the trapped store, providing the bridge between the
Section 10 temporary output and the player hitbox matrix.
"""
from __future__ import annotations

import argparse
import struct
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from frame_wait import wait_frames  # noqa: E402
from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from refill import refill_all  # noqa: E402


BASE = 0x8C196D3C
OTHER = 0x8C19978C
SLOT0 = 0x314
BOXID = BASE + SLOT0 + 4
MOTIONS = {
    "236236": ("DOWN", "DOWNRIGHT", "RIGHT",
                "DOWN", "DOWNRIGHT", "RIGHT"),
    "214214": ("DOWN", "DOWNLEFT", "LEFT",
                "DOWN", "DOWNLEFT", "LEFT"),
}


def state(client: GdbClient) -> dict[str, object]:
    data = client.read_mem(BASE, 0x400)
    return {
        "action": struct.unpack_from("<H", data, 0xEC)[0],
        "fid": struct.unpack_from("<H", data, 0x2A4)[0] & 0xFFF,
        "mask": data[0x39E],
        "slot0": data[SLOT0:SLOT0 + 10].hex(" "),
        "boxid": data[SLOT0 + 4],
    }


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--button", choices=("BTN_NORTH", "BTN_WEST"),
                    default="BTN_NORTH", help="A=north, C=west")
    ap.add_argument("--motion", choices=tuple(MOTIONS), default="236236")
    ap.add_argument("--seconds", type=float, default=8.0)
    ap.add_argument("--p1-x", type=int, default=820)
    ap.add_argument("--p2-x", type=int, default=1400,
                    help="far enough to avoid hit/block interference")
    args = ap.parse_args()

    client = GdbClient()
    pad = PadSeq("P1")
    watching = False
    try:
        client.interrupt()
        client.write_mem(BASE, struct.pack("<H", args.p1_x & 0xFFFF))
        client.write_mem(OTHER, struct.pack("<H", args.p2_x & 0xFFFF))
        refill_all(client)  # includes P1/P2 super and tag meters
        pad.send("HAT:NEUTRAL")
        for button in ("BTN_NORTH", "BTN_WEST"):
            pad.send(f"{button}:0")
        wait_frames(client, 30)
        for direction in MOTIONS[args.motion]:
            pad.send(f"HAT:{direction}")
            wait_frames(client, 2)
        pad.send("HAT:RIGHT")
        client.insert_write_watch(BOXID, 1)
        watching = True
        pad.send(f"{args.button}:1")
        client.cont()

        deadline = time.monotonic() + args.seconds
        samples = 0
        while time.monotonic() < deadline:
            try:
                reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
            except (TimeoutError, OSError):
                break
            if not reply.startswith("S"):
                print(f"unexpected stop: {reply!r}", flush=True)
                break
            regs = client.read_regs()
            before = state(client)
            action = int(before["action"])
            if watching:
                client.remove_write_watch(BOXID, 1)
                watching = False
            # The trap is before mov.b; execute exactly that store so the
            # post-state records the value actually committed to the slot.
            step_reply = client.step()
            after = state(client)
            samples += 1
            print({
                "sample": samples,
                "action": action,
                "fid": before["fid"],
                "pc": hex(regs[16]),
                "r0": hex(regs[0]),
                "r2": hex(regs[2]),
                "r5_section10": hex(regs[5]),
                "step": step_reply,
                "after": after,
            }, flush=True)
            if action in (204, 205):
                break
            client.insert_write_watch(BOXID, 1)
            watching = True
            client.cont()
        pad.send(f"{args.button}:0")
        pad.send("HAT:NEUTRAL")
        client.interrupt()
    finally:
        if watching:
            try:
                client.remove_write_watch(BOXID, 1)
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
