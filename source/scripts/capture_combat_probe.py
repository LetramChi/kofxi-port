#!/usr/bin/env python3
"""Capture combat evidence for one controlled KOF XI experiment.

The capture is deliberately small and deterministic: one record per real
Flycast VBlank, both active player structs, and the health/stun/guard values
from the corresponding team ``playerExtra`` entries.  It is meant to be run
while the operator performs one whiff, hit, or block trial.

Usage (with the patched flycast-gdb and both virtual pads running):
    python scripts/capture_combat_probe.py --frames 240 --label ash-5a-hit

The output is NDJSON and can be compared with
``scripts/analyze_combat_probe.py``.  No field is called damage or stun by
this script; it records the observed counters and lets the analyzer classify
their deltas.
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from frame_wait import wait_frames  # noqa: E402
from gdb_client import GdbClient  # noqa: E402


PLAYERS = {"P1": 0x8C196D3C, "P2": 0x8C19978C}
TEAMS = {"P1": 0x8C27CB54, "P2": 0x8C27CD4C}
PLAYER_EXTRA_OFFSET = 0x150
PLAYER_EXTRA_STRIDE = 0x20
PLAYER_EXTRA_POINT = 0x03


def u8(data: bytes, off: int) -> int:
    return data[off]


def u16(data: bytes, off: int) -> int:
    return struct.unpack_from("<H", data, off)[0]


def s16(data: bytes, off: int) -> int:
    return struct.unpack_from("<h", data, off)[0]


def u32(data: bytes, off: int) -> int:
    return struct.unpack_from("<I", data, off)[0]


def player_record(raw: bytes) -> dict:
    """Extract fields with an established layout plus raw probe windows."""
    return {
        "actionID": u16(raw, 0x0EC),
        "prevActionID": u16(raw, 0x0EE),
        "actionSignal": s16(raw, 0x0F2),
        "actionCategory": u8(raw, 0x204),
        "animDataPtr": u32(raw, 0x200),
        "frame_id": u16(raw, 0x2A4) & 0x0FFF,
        "frame_id_flags": u16(raw, 0x2A4) >> 12,
        "spriteOffsetX": s16(raw, 0x2A8),
        "spriteOffsetY": s16(raw, 0x2AA),
        "hitboxesActive": u8(raw, 0x39E),
        "position": [u16(raw, 0x00), u16(raw, 0x02)],
        "cursors": {
            "sec4_3f8": u32(raw, 0x3F8),
            "sec4_3fc": u32(raw, 0x3FC),
        },
        # Kept raw until a writer/reader is identified.  This window contains
        # likely gameplay state, but naming bytes from a diff would be unsafe.
        "state_probe": raw[0x3A0:0x4F0].hex(),
        "hitbox_bytes": raw[0x314:0x35A].hex(),
    }


def active_extra(client: GdbClient, team_base: int) -> dict:
    team = client.read_mem(team_base, 0x1B0)
    point = team[PLAYER_EXTRA_POINT]
    off = PLAYER_EXTRA_OFFSET + point * PLAYER_EXTRA_STRIDE
    return {
        "point": point,
        "char_id": team[off],
        "health": u16(team, off + 0x04),
        "visibleHealth": u16(team, off + 0x06),
        "stun_counter": u16(team, off + 0x08),
        "guard_counter": u16(team, off + 0x0A),
        "teamPosition": team[off + 0x0C],
    }


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--frames", type=int, default=240)
    ap.add_argument("--label", required=True)
    ap.add_argument("--out-dir", type=Path, default=ROOT / "memorysnapshots" / "sessions")
    args = ap.parse_args()
    if args.frames < 1:
        ap.error("--frames debe ser positivo")

    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    out = args.out_dir / f"combat_{args.label}_{timestamp}"
    out.mkdir(parents=True, exist_ok=True)
    path = out / "capture.ndjson"

    client = GdbClient()
    try:
        with path.open("w", encoding="utf-8") as stream:
            for frame in range(args.frames):
                client.interrupt()
                row = {"sample": frame, "label": args.label}
                for side, base in PLAYERS.items():
                    raw = client.read_mem(base, 0x584)
                    row[side] = player_record(raw)
                    row[side]["resource"] = active_extra(client, TEAMS[side])
                stream.write(json.dumps(row, ensure_ascii=False) + "\n")
                stream.flush()
                client.cont()
                if frame + 1 < args.frames:
                    wait_frames(client, 1)
        print(f"{args.frames} muestras -> {path}")
    finally:
        client.close()


if __name__ == "__main__":
    main()
