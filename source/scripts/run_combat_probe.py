#!/usr/bin/env python3
"""Launch a fight state and capture two reproducible Ash normal-hit attempts."""
from __future__ import annotations

import argparse
import json
import pathlib
import socket
import struct
import subprocess
import sys
import time
from datetime import datetime

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD = DEBUGGER / "virtual_pad_daemon.py"
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(DEBUGGER))

from capture_combat_probe import active_extra, player_record  # noqa: E402
from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from refill import refill_all  # noqa: E402


PLAYERS = {"P1": 0x8C196D3C, "P2": 0x8C19978C}


def assert_gdb_free() -> None:
    try:
        sock = socket.create_connection(("127.0.0.1", 3263), timeout=0.25)
    except OSError:
        return
    sock.close()
    raise RuntimeError("GDB 3263 ya está ocupado; no se inicia otro Flycast")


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


def sample(client: GdbClient, index: int, label: str) -> dict:
    row = {"sample": index, "label": label}
    for side, base in PLAYERS.items():
        raw = client.read_mem(base, 0x584)
        row[side] = player_record(raw)
        row[side]["resource"] = active_extra(client, 0x8C27CB54 if side == "P1" else 0x8C27CD4C)
    return row


def advance_wall_frame(client: GdbClient, delay: float = 0.022) -> None:
    """Advance one capture step using a bounded wall-clock interval."""
    client.cont()
    time.sleep(delay)
    client.interrupt()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--slot", type=int, default=2)
    parser.add_argument("--frames", type=int, default=300)
    parser.add_argument("--settle", type=float, default=8.0)
    args = parser.parse_args()
    assert_gdb_free()
    for side in ("P1", "P2"):
        remove_stale_pad_socket(side)
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    out_dir = ROOT / "memorysnapshots" / "sessions" / f"combat_live_ash_{stamp}"
    out_dir.mkdir(parents=True, exist_ok=True)
    path = out_dir / "capture.ndjson"
    children = []
    client = None
    pads = []
    try:
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD), side], cwd=DEBUGGER, start_new_session=True
            ))
            # Flycast enumerates SDL devices in discovery order.  Give each
            # daemon time to register so P1 remains joystick 0 and P2 joystick
            # 1, matching the player object addresses used below.
            time.sleep(0.2)
        config = (
            "config:Debug.GDBEnabled=yes,"
            "config:Debug.GDBWaitForConnection=no,"
            "config:Dreamcast.AutoLoadState=yes,"
            f"config:Dreamcast.SavestateSlot={args.slot}"
        )
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(ROM)],
            cwd=DEBUGGER, start_new_session=True
        ))
        time.sleep(args.settle)
        client = GdbClient()
        client.cont()
        time.sleep(0.5)
        client.interrupt()
        pads = [PadSeq("P1"), PadSeq("P2")]
        p1, p2 = pads
        for pad in pads:
            pad.send("HAT:NEUTRAL")
            for button in ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"):
                pad.send(f"{button}:0")
        refill_all(client)
        p2_raw = client.read_mem(PLAYERS["P2"], 0x20)
        opponent_x = int.from_bytes(p2_raw[0:2], "little")
        write_position(client, PLAYERS["P1"], opponent_x - 48)
        client.cont()
        time.sleep(0.15)
        client.interrupt()
        # The restored state can apply one position update while settling;
        # write the four coordinate mirrors again immediately before the
        # baseline so the 48-unit contact distance survives into LK startup.
        write_position(client, PLAYERS["P1"], opponent_x - 48)
        with path.open("w", encoding="utf-8") as stream:
            row = sample(client, -1, "baseline-before-cancel")
            stream.write(json.dumps(row, ensure_ascii=False) + "\n")
            stream.flush()
            client.interrupt()
            # Keep the emulator running across the complete cancel sequence.
            # Pausing between LK and the command normal loses the cancel
            # window; sending while stopped cannot enter an action at all.
            client.cont()
            p1.send("BTN_SOUTH:1")
            p1.sleep(0.05)
            p1.send("BTN_SOUTH:0")
            p1.sleep(0.85)
            p1.send("HAT:RIGHT")
            p1.sleep(0.03)
            p1.send("BTN_NORTH:1")
            p1.sleep(0.05)
            p1.send("BTN_NORTH:0")
            p1.send("HAT:NEUTRAL")
            client.interrupt()
            for frame in range(args.frames):
                advance_wall_frame(client)
                row = sample(client, frame, "ash-close-lk-cancel-messidor")
                stream.write(json.dumps(row, ensure_ascii=False) + "\n")
                stream.flush()
        print(path)
        return 0
    finally:
        for pad in pads:
            pad.close()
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
