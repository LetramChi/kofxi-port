#!/usr/bin/env python3
"""Capture one real Ash normal-hit trial with a single Flycast instance.

The launcher refuses to start if GDB is already occupied.  It starts one
Flycast and two pad daemons, uses one PadSeq connection for the selected game
side, and never refills health after the baseline has been recorded.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import socket
import struct
import subprocess
import sys
import time
import os

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD_DAEMON = DEBUGGER / "virtual_pad_daemon.py"
sys.path.insert(0, str(DEBUGGER))
from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from refill import refill_all  # noqa: E402

ASH = 0x8C196D3C
OPPONENT = 0x8C19978C
P1_TEAM = 0x8C27CB54
P2_TEAM = 0x8C27CD4C


def u16(raw: bytes, off: int) -> int:
    return struct.unpack_from("<H", raw, off)[0]


def assert_gdb_free(port: int) -> None:
    try:
        sock = socket.create_connection(("127.0.0.1", port), timeout=0.25)
    except OSError:
        return
    sock.close()
    raise RuntimeError(f"GDB {port} ya está ocupado; no se inicia otro Flycast")


def remove_stale_pad_socket(side: str) -> None:
    path = pathlib.Path(f"/tmp/kof_pad_{side.lower()}.sock")
    if not path.exists():
        return
    try:
        sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        sock.settimeout(0.2)
        sock.connect(str(path))
    except OSError:
        path.unlink(missing_ok=True)
    else:
        sock.close()
        raise RuntimeError(f"daemon de pad {side} ya está activo")


def write_position(client: GdbClient, base: int, value: int) -> None:
    payload = struct.pack("<H", value & 0xFFFF)
    for offset in (0x000, 0x00A, 0x00E, 0x012, 0x03C):
        client.write_mem(base + offset, payload)


def snapshot(client: GdbClient, opponent_base: int, opponent_slot: int = 0) -> dict:
    ash = client.read_mem(ASH, 0x500)
    opponent = client.read_mem(opponent_base, 0x500)
    team = client.read_mem(P2_TEAM, 0x1B0)
    # team[3] is not reliable during/after a tag.  The object selected by the
    # player table and the team record must use the same roster slot.
    active = 0x150 + opponent_slot * 0x20
    return {
        "ash_action": u16(ash, 0xEC),
        "ash_prev_action": u16(ash, 0xEE),
        "opponent_action": u16(opponent, 0xEC),
        "ash_x": u16(ash, 0x00),
        "opponent_x": u16(opponent, 0x00),
        "opponent_health": u16(team, active + 0x04),
        "opponent_visible_health": u16(team, active + 0x06),
        "opponent_stun": u16(team, active + 0x08),
        "opponent_guard": u16(team, active + 0x0A),
        "opponent_char_id": team[active],
        "opponent_base": f"0x{opponent_base:08X}",
        "opponent_descriptor_dc": u16(opponent, 0xDC),
        "opponent_selector_ea": u16(opponent, 0xEA),
    }


def sample(client: GdbClient, label: str, index: int, opponent_base: int, opponent_slot: int = 0) -> dict:
    client.interrupt()
    row = {"sample": index, "label": label, **snapshot(client, opponent_base, opponent_slot)}
    client.cont()
    return row


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3263")))
    ap.add_argument("--reuse-pads", action="store_true",
                    help="usa los daemons P1/P2 ya activos en vez de crear otros")
    ap.add_argument("--pad", choices=("P1", "P2"), default="P1")
    ap.add_argument("--samples", type=int, default=80)
    ap.add_argument("--interval", type=float, default=0.08)
    ap.add_argument("--out", type=pathlib.Path, required=True)
    ap.add_argument("--tag-p2", type=int, choices=(1, 2), default=None,
                    help="tag P2 to roster slot 1 or 2 before the hit")
    ap.add_argument("--block", action="store_true",
                    help="hold P2 back during the attack to capture the guarded branch")
    ap.add_argument("--distance", type=int, default=48,
                    help="initial horizontal distance in game units (Ash starts at opponent_x-distance)")
    ap.add_argument("--block-direction", choices=("left", "right"), default="right",
                    help="dirección mantenida por P2 en la rama --block")
    ap.add_argument("--block-delay", type=float, default=0.05,
                    help="segundos después del inicio del ataque para aplicar la defensa")
    ap.add_argument("--block-release-after", type=float, default=None,
                    help="segundos después del ataque para soltar la defensa durante el muestreo")
    ap.add_argument("--move", choices=("close-lk", "messidor"), default="close-lk",
                    help="select the controlled Ash move; Messidor uses forward+LP")
    args = ap.parse_args()
    assert_gdb_free(args.gdb_port)
    if not args.reuse_pads:
        for side in ("P1", "P2"):
            remove_stale_pad_socket(side)

    children: list[subprocess.Popen] = []
    client = None
    pad = None
    tag_pad = None
    defender_pad = None
    try:
        # Deliberately sequential construction: only one Flycast process is
        # ever created by this tool.
        if not args.reuse_pads:
            for side in ("P1", "P2"):
                children.append(subprocess.Popen([sys.executable, str(PAD_DAEMON), side], cwd=DEBUGGER, start_new_session=True))
                time.sleep(0.2)
        config = (
            "config:Debug.GDBEnabled=yes,"
            "config:Debug.GDBWaitForConnection=no,"
            f"config:Debug.GDBPort={args.gdb_port},"
            "config:Dreamcast.AutoLoadState=yes,"
            f"config:Dreamcast.SavestateSlot={args.slot}"
        )
        children.append(subprocess.Popen([str(DEBUGGER / "flycast-gdb"), "-config", config, str(ROM)], cwd=DEBUGGER, start_new_session=True))
        time.sleep(8.0)
        client = GdbClient(port=args.gdb_port)
        client.cont()
        time.sleep(0.4)
        client.interrupt()
        pad = PadSeq(args.pad)
        pad.send("HAT:NEUTRAL")
        for button in ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"):
            pad.send(f"{button}:0")
        client.cont()
        time.sleep(0.4)
        client.interrupt()
        refill_all(client)
        opponent_base = OPPONENT
        opponent_slot = 0
        before = snapshot(client, opponent_base)
        tag_rows = []
        if args.tag_p2 is not None:
            tag_pad = PadSeq("P2")
            tag_pad.send("BTN_SOUTH:1")
            tag_pad.send("BTN_EAST:1")
            client.cont()
            time.sleep(0.08)
            tag_pad.send("BTN_SOUTH:0")
            tag_pad.send("BTN_EAST:0")
            for index in range(50):
                time.sleep(0.08)
                client.interrupt()
                team_probe = client.read_mem(P2_TEAM, 0x1B0)
                point = team_probe[3]
                active_base = None
                active_slot = None
                active_facing = None
                target_char = team_probe[0x150 + args.tag_p2 * 0x20]
                table = client.read_mem(0x8C217FD0, 12 * 4)
                for table_index in range(12):
                    candidate = struct.unpack_from("<I", table, table_index * 4)[0]
                    if not candidate:
                        continue
                    candidate_data = client.read_mem(candidate, 0xF0)
                    facing = candidate_data[0x8C]
                    action_id = u16(candidate_data, 0xEC)
                    selector = u16(candidate_data, 0xEA)
                    if selector == target_char and facing != 0x3E:
                        active_base, active_slot, active_facing = candidate, args.tag_p2, facing
                        active_action = action_id
                        break
                if active_base is None:
                    active_base = OPPONENT + point * 0xE04
                    active_slot = point
                    active_facing = client.read_mem(active_base + 0x8C, 1)[0]
                    active_action = u16(client.read_mem(active_base + 0xEC, 2), 0)
                opponent_base = active_base
                opponent_slot = active_slot
                tag_rows.append({
                    "sample": index,
                    "point": point,
                    "active_slot": active_slot,
                    "facing": active_facing,
                    "action": active_action,
                    "char_id": team_probe[0x150 + active_slot * 0x20],
                    "base": f"0x{opponent_base:08X}",
                })
                client.cont()
                if active_slot == args.tag_p2 and tag_rows[-1]["action"] == 0:
                    break
            tag_pad.send("HAT:NEUTRAL")
            if not tag_rows or tag_rows[-1]["active_slot"] != args.tag_p2:
                raise RuntimeError(f"P2 no llegó al slot solicitado: {tag_rows[-1] if tag_rows else None}")
            # A successful tag can leave Ash in a transition action for a few
            # frames.  Do not use that state as the attack baseline.
            settled = None
            for _ in range(100):
                time.sleep(0.08)
                client.interrupt()
                settled = snapshot(client, opponent_base, opponent_slot)
                client.cont()
                if settled["ash_action"] == 0:
                    break
            if settled is None or settled["ash_action"] != 0:
                raise RuntimeError(f"Ash no quedó idle después del tag: {settled}")
        before = snapshot(client, opponent_base, opponent_slot)
        if not 0 < args.distance < 0x8000:
            raise ValueError("--distance must be between 1 and 32767")
        write_position(client, ASH, (before["opponent_x"] - args.distance) & 0xFFFF)
        baseline = snapshot(client, opponent_base, opponent_slot)
        client.cont()
        # Let the restored state settle before issuing either the attack or
        # the defensive input.  Without this delay the first pad edge can be
        # lost while Flycast is still leaving the debugger stop.
        time.sleep(0.15)
        if args.move == "messidor":
            pad.send("HAT:RIGHT")
            time.sleep(0.03)
            pad.send("BTN_NORTH:1")
            time.sleep(0.05)
            pad.send("BTN_NORTH:0")
            pad.send("HAT:NEUTRAL")
        elif args.block:
            defender_pad = PadSeq("P2")
            # P2 starts on the right and faces left.  Trigger Ash first, then
            # press back during startup; holding back from the baseline lets
            # the defender walk out of close range before contact.
            pad.send("BTN_SOUTH:1")
            if args.block_delay < 0:
                raise ValueError("--block-delay no puede ser negativo")
            time.sleep(args.block_delay)
            defender_pad.send(f"HAT:{args.block_direction.upper()}")
            time.sleep(0.03)
            pad.send("BTN_SOUTH:0")
        else:
            pad.send("BTN_SOUTH:1")
            time.sleep(0.07)
            pad.send("BTN_SOUTH:0")
        rows = []
        block_released = False
        for index in range(args.samples):
            time.sleep(args.interval)
            elapsed = (index + 1) * args.interval
            if (args.block and args.block_release_after is not None
                    and not block_released
                    and elapsed >= args.block_release_after):
                defender_pad.send("HAT:NEUTRAL")
                block_released = True
            label = "ash-messidor-real-health" if args.move == "messidor" else "ash-close-lk-real-health"
            rows.append(sample(client, label, index, opponent_base, opponent_slot))
        pad.send("HAT:NEUTRAL")
        if defender_pad is not None:
            defender_pad.send("HAT:NEUTRAL")
        result = {
            "slot": args.slot,
            "pad": args.pad,
            "baseline": baseline,
            "tag_p2_slot": args.tag_p2,
            "defender_block": args.block,
            "move": args.move,
            "tag_samples": tag_rows,
            "samples": rows,
            "health_deltas": sorted({baseline["opponent_health"] - row["opponent_health"] for row in rows}),
            "initial_distance": args.distance,
            "block_direction": args.block_direction if args.block else None,
            "block_delay": args.block_delay if args.block else None,
            "block_release_after": args.block_release_after if args.block else None,
            "block_released_during_sampling": block_released,
            "protocol": "single-flycast-preflight; teleport Ash to opponent_x-distance; refill before baseline only",
        }
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(args.out)
        return 0
    finally:
        if pad is not None:
            pad.close()
        if tag_pad is not None:
            tag_pad.close()
        if defender_pad is not None:
            defender_pad.close()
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
