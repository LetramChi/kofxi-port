#!/usr/bin/env python3
"""Probe Gato super inputs while sampling the live player structure.

The probe assumes a single Flycast-GDB instance is already running with Gato
as P1.  It uses the opt-in VBlank stop, so every sample is tied to emulated
time rather than a wall-clock sleep.  It is observational: it never guesses
that an extra is a hitbox.
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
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
BUTTONS = ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST")
MOTIONS = {
    "236": ("DOWN", "DOWNRIGHT", "RIGHT"),
    "236236": ("DOWN", "DOWNRIGHT", "RIGHT",
                "DOWN", "DOWNRIGHT", "RIGHT"),
    "214214": ("DOWN", "DOWNLEFT", "LEFT",
                "DOWN", "DOWNLEFT", "LEFT"),
}


def sample(client: GdbClient, base: int) -> dict:
    data = client.read_mem(base, 0x400)
    boxes = []
    for slot in range(7):
        off = 0x314 + slot * 10
        boxes.append({
            "slot": slot,
            "raw": data[off:off + 10].hex(" "),
            "box_id": data[off + 4],
            "half_w": data[off + 8],
            "half_h": data[off + 9],
        })
    s16 = lambda off: struct.unpack_from("<h", data, off)[0]
    u16 = lambda off: struct.unpack_from("<H", data, off)[0]
    u32 = lambda off: struct.unpack_from("<I", data, off)[0]
    action = u16(0xEC)
    p200 = u32(0x200)
    return {
        "action": action,
        "fid": u16(0x2A4) & 0xFFF,
        "pos_x": u16(0),
        "vel_24": s16(0x24),
        "vel_54": s16(0x54),
        "mask": data[0x39E],
        "p200": p200,
        "p208": u32(0x208),
        "p250": u32(0x250),
        "p3f8": u32(0x3F8),
        "p3fc": u32(0x3FC),
        "boxes": boxes,
        # p200==0 is also seen during hitstun/reaction (e.g. action 308), so
        # it must not be conflated with the tag state.
        "probe_valid": action != 330 and p200 != 0,
        "invalid_reason": (
            "noncombat-state (action=330; tag suspected)" if action == 330 else
            f"player-pointer-null (action={action})" if p200 == 0 else None
        ),
    }


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--pad", choices=("P1", "P2"), default="P1")
    ap.add_argument("--button", choices=BUTTONS, default="BTN_NORTH",
                    help="botón P; 236236A/C de Gato producen actions 204/205")
    ap.add_argument("--motion", choices=tuple(MOTIONS), default="236236",
                    help="motion a probar, relativo al facing de P1")
    ap.add_argument("--p1-x", type=int, default=820)
    ap.add_argument("--p2-x", type=int, default=835)
    ap.add_argument("--post-frames", type=int, default=90)
    ap.add_argument("--settle-frames", type=int, default=30,
                    help="frames de idle antes del motion")
    args = ap.parse_args()

    client = GdbClient()
    pad = PadSeq(args.pad)
    previous = None

    def emit(frame: int, phase: str) -> None:
        nonlocal previous
        state = sample(client, BASE)
        comparable = {k: v for k, v in state.items() if k != "boxes"}
        comparable["boxes"] = [(b["box_id"], b["half_w"], b["half_h"])
                                for b in state["boxes"]]
        if comparable != previous:
            print(json.dumps({"frame": frame, "phase": phase, **state},
                             separators=(",", ":")), flush=True)
            previous = comparable

    def neutral() -> None:
        pad.send("HAT:NEUTRAL")
        for button in BUTTONS:
            pad.send(f"{button}:0")

    try:
        client.interrupt()
        client.write_mem(BASE, struct.pack("<H", args.p1_x & 0xFFFF))
        client.write_mem(OTHER, struct.pack("<H", args.p2_x & 0xFFFF))
        # Keep both teams and the round funded.  This uses the already
        # validated byte-wise writes for both meters instead of duplicating
        # their addresses here.
        refill_all(client)
        neutral()
        emit(0, "initial")

        frame = 0
        if args.settle_frames:
            wait_frames(client, args.settle_frames)
            frame += args.settle_frames
            emit(frame, "settled")
        for direction in MOTIONS[args.motion]:
            pad.send(f"HAT:{direction}")
            wait_frames(client, 2)
            frame += 2
            emit(frame, "motion")
        pad.send("HAT:RIGHT")
        pad.send(f"{args.button}:1")
        wait_frames(client, 4)
        frame += 4
        emit(frame, "button")
        pad.send(f"{args.button}:0")
        pad.send("HAT:NEUTRAL")

        for _ in range(args.post_frames):
            wait_frames(client, 1)
            frame += 1
            emit(frame, "post")
    finally:
        neutral()
        try:
            client.cont()
        except Exception:
            pass
        pad.close()
        client.close()


if __name__ == "__main__":
    main()
