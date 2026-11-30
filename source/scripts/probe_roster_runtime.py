#!/usr/bin/env python3
"""Read the live roster/object selectors from a KOF XI fight savestate.

This is an inventory probe, not a gameplay mutation.  It records the team
character IDs and the selector fields that feed the UNI combat descriptor
route, together with the static pair table copied into RAM by the game.
"""
from __future__ import annotations

import argparse
import json
import os
import pathlib
import subprocess
import sys
import time

sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient


DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD = DEBUGGER / "virtual_pad_daemon.py"
TEAM_BASES = {"P1": 0x8C27CB54, "P2": 0x8C27CD4C}
OBJECT_BASES = {"P1": 0x8C196D3C, "P2": 0x8C19978C}


def u16(data: bytes, off: int) -> int:
    return int.from_bytes(data[off:off + 2], "little")


def u32(data: bytes, off: int) -> int:
    return int.from_bytes(data[off:off + 4], "little")


def team_snapshot(client: GdbClient, base: int) -> dict:
    raw = client.read_mem(base, 0x1B0)
    slots = []
    for index in range(3):
        off = 0x150 + index * 0x20
        slots.append({
            "slot": index,
            "char_id": raw[off],
            "health": u16(raw, off + 4),
            "visible_health": u16(raw, off + 6),
            "stun": u16(raw, off + 8),
            "guard": u16(raw, off + 10),
        })
    return {"leader": raw[1], "point": raw[3], "slots": slots}


def object_snapshot(client: GdbClient, base: int) -> dict:
    raw = client.read_mem(base, 0x500)
    return {
        "descriptor_dc": u32(raw, 0xDC),
        "selector_ea": u16(raw, 0xEA),
        "sec18_cursor_208": u32(raw, 0x208),
        "sec18_cursor_250": u32(raw, 0x250),
        "effect_pointer_f8": u32(raw, 0xF8),
        "health_target_4ec": u16(raw, 0x4EC),
        "action_id": u16(raw, 0xEC),
    }


def player_table_snapshot(client: GdbClient) -> list[dict]:
    raw = client.read_mem(0x8C217FD0, 12 * 4)
    result = []
    for slot in range(12):
        base = u32(raw, slot * 4)
        if not base:
            continue
        data = client.read_mem(base, 0x300)
        result.append({
            "slot": slot,
            "base": f"0x{base:08X}",
            "facing": data[0x8C],
            "action_id": u16(data, 0xEC),
            "anim_data_ptr": f"0x{u32(data, 0x200):08X}",
            "candidate_ids": sorted({
                data[offset]
                for offset in range(0x300)
                if data[offset] in (0, 1, 2)
            }),
        })
    return result


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--slot", type=int, default=2)
    parser.add_argument("--settle", type=float, default=6.0)
    parser.add_argument("--sweep-side", choices=("P1", "P2"), default=None)
    parser.add_argument("--points", default=None, help="comma-separated team.point values to probe")
    parser.add_argument("--settle-after", type=float, default=0.35)
    parser.add_argument("--gdb-port", type=int,
                        default=int(os.environ.get("KOFXI_GDB_PORT", "3300")))
    args = parser.parse_args()
    children = []
    client = None
    try:
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD), side],
                cwd=DEBUGGER,
                start_new_session=True,
            ))
        config = (
            "config:Debug.GDBEnabled=yes,"
            "config:Debug.GDBWaitForConnection=no,"
            "config:Dreamcast.AutoLoadState=yes,"
            f"config:Dreamcast.SavestateSlot={args.slot},"
            f"config:Debug.GDBPort={args.gdb_port}"
        )
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(ROM)],
            cwd=DEBUGGER,
            start_new_session=True,
        ))
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.interrupt()
        points = [None]
        if args.points is not None:
            points = [int(value, 0) for value in args.points.split(",")]
        samples = []
        for point in points:
            if point is not None:
                base = TEAM_BASES[args.sweep_side]
                client.write_mem(base + 3, bytes([point & 0xFF]))
                client.cont()
                time.sleep(args.settle_after)
                client.interrupt()
            samples.append({
                "point_written": point,
                "teams": {side: team_snapshot(client, base) for side, base in TEAM_BASES.items()},
                "objects": {side: object_snapshot(client, base) for side, base in OBJECT_BASES.items()},
                "player_table": player_table_snapshot(client),
            })
        result = {
            "slot": args.slot,
            "sweep_side": args.sweep_side,
            "samples": samples,
            "pair_table_0x8c12f320": client.read_mem(0x8C12F320, 0x100).hex(),
        }
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    finally:
        if client is not None:
            client.close()
        for child in reversed(children):
            if child.poll() is None:
                child.terminate()
        for child in reversed(children):
            try:
                child.wait(timeout=3)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait(timeout=3)


if __name__ == "__main__":
    raise SystemExit(main())
