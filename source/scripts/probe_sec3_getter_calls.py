#!/usr/bin/env python3
"""Capture calls to the direct Character Descriptor Sec3 getter.

The breakpoint is placed at ``0x8C0BCA26`` rather than on the descriptor
field.  This records the selector passed by every direct caller and SH-4 PR,
which is the missing link between an action and the descriptor's Sec3
pointer.  The probe does not claim that the selector is an actionID; that
requires correlating the caller's object and the loaded Sec1/descriptor row.
"""
from __future__ import annotations

import argparse
import json
import os
import pathlib
import socket
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD_DAEMON = DEBUGGER / "virtual_pad_daemon.py"
GETTER = 0x8C0BCA26
sys.path.insert(0, str(DEBUGGER))

from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402


def assert_free(port: int) -> None:
    try:
        sock = socket.create_connection(("127.0.0.1", port), timeout=0.25)
    except OSError:
        return
    sock.close()
    raise RuntimeError(f"GDB {port} ya está ocupado")


def remove_stale_pad(side: str) -> None:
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


def action_sequence(transition_input: bool) -> list[tuple[str, str]]:
    actions = [("neutral", "NEUTRAL")]
    if transition_input:
        actions += [
            ("coin", "BTN_SELECT"),
            ("start", "BTN_START"),
            ("start-again", "BTN_START"),
            ("menu-right", "HAT:RIGHT"),
            ("menu-left", "HAT:LEFT"),
            ("menu-confirm", "BTN_NORTH"),
            ("menu-confirm-start", "BTN_START"),
        ]
    actions += [
        ("forward", "HAT:RIGHT"),
        ("back", "HAT:LEFT"),
        ("down", "HAT:DOWN"),
        ("jump", "HAT:UP"),
        ("close-lk", "BTN_SOUTH"),
        ("close-lp", "BTN_NORTH"),
        ("special", "BTN_WEST"),
        ("heavy-special", "BTN_EAST"),
    ]
    return actions


def send_action(pad: PadSeq, command: str) -> None:
    if command.startswith("BTN_"):
        pad.send(f"{command}:1")
        time.sleep(0.06)
        pad.send(f"{command}:0")
    else:
        pad.send(command)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3278")))
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--window", type=float, default=0.8)
    ap.add_argument("--transition-input", action="store_true")
    ap.add_argument("--rom", type=pathlib.Path, default=ROM)
    ap.add_argument("--json-output", type=pathlib.Path)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    assert_free(args.gdb_port)
    for side in ("P1", "P2"):
        remove_stale_pad(side)
    children: list[subprocess.Popen] = []
    client = None
    pad = None
    actions = action_sequence(args.transition_input)
    result = {
        "file": "0004_0000.UNI",
        "getter": hex(GETTER),
        "descriptor_offset": "0x24",
        "savestate_slot": args.slot,
        "scope": "bounded direct-getter execution probe; selector and PR only",
        "actions": [{"label": label, "command": command} for label, command in actions],
        "hits": [],
    }
    try:
        child_output = subprocess.DEVNULL if args.quiet else None
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD_DAEMON), side], cwd=DEBUGGER,
                start_new_session=True, stdout=child_output, stderr=child_output))
            time.sleep(0.2)
        config = (
            "config:Debug.GDBEnabled=yes,"
            "config:Debug.GDBWaitForConnection=no,"
            "config:Dreamcast.AutoLoadState=yes,"
            f"config:Dreamcast.SavestateSlot={args.slot},"
            f"config:Debug.GDBPort={args.gdb_port}"
        )
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(args.rom)],
            cwd=DEBUGGER, start_new_session=True,
            stdout=child_output, stderr=child_output))
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.cont()
        time.sleep(0.4)
        client.interrupt()
        client.insert_exec_breakpoint(GETTER)
        pad = PadSeq("P1")
        pad.send("HAT:NEUTRAL")
        client.cont()
        for label, command in actions:
            send_action(pad, command)
            deadline = time.monotonic() + args.window
            while time.monotonic() < deadline:
                try:
                    reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
                except (TimeoutError, socket.timeout):
                    break
                if not reply.startswith("S"):
                    break
                regs = client.read_regs()
                result["hits"].append({
                    "action": label,
                    "pc": hex(regs[16]),
                    "selector_r4": hex(regs[4] & 0xFFFF),
                    "return_pr": hex(regs[17]),
                    "callsite_before_delay_slot": hex((regs[17] - 4) & 0xFFFFFFFF),
                    "entry_registers_r0_r7": [hex(value) for value in regs[:8]],
                })
                client.step()
                client.cont()
            pad.send("NEUTRAL")
        client.interrupt()
        result["hit_count"] = len(result["hits"])
        result["selectors"] = sorted({hit["selector_r4"] for hit in result["hits"]})
        encoded = json.dumps(result, indent=2)
        print(encoded)
        if args.json_output:
            args.json_output.write_text(encoded + "\n", encoding="utf-8")
        return 0
    finally:
        if pad is not None:
            pad.close()
        if client is not None:
            try:
                client.remove_exec_breakpoint(GETTER)
            except Exception:
                pass
            try:
                client.interrupt()
            except Exception:
                pass
            client.close()
        for child in children:
            child.terminate()
        for child in children:
            try:
                child.wait(timeout=2)
            except subprocess.TimeoutExpired:
                child.kill()


if __name__ == "__main__":
    raise SystemExit(main())
