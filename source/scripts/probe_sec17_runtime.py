#!/usr/bin/env python3
"""Capture the live arguments of the Sec17 combat-state reader.

The probe deliberately records raw values.  Static Ghidra work identifies
0x8C06EAE4 as the caller and 0x8C0BD116 as the common signed-byte reader, but
does not justify gameplay names for the selected rows yet.
"""
from __future__ import annotations

import argparse
import json
import os
import pathlib
import socket
import struct
import subprocess
import sys
import time

DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD_DAEMON = DEBUGGER / "virtual_pad_daemon.py"
CALLER = 0x8C06EAE4
READER = 0x8C0BD116
CALL_SITES = {
    0x8C06EC4A: "uni_sec17_apply_combat_state_callsite_mode1",
    0x8C06ECAE: "uni_sec17_apply_combat_state_callsite_mode0",
}
BREAKPOINTS = {
    **CALL_SITES,
    CALLER: "uni_sec17_apply_combat_state",
    READER: "uni_sec17_read_signed_byte",
}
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


def valid_ram(pointer: int) -> bool:
    return 0x8C000000 <= pointer < 0x8D000000


def read_object_fields(client: GdbClient, pointer: int) -> dict[str, object]:
    fields: dict[str, object] = {"object": hex(pointer)}
    if not valid_ram(pointer):
        fields["object_unreadable"] = True
        return fields
    for name, offset, size in (
        ("descriptor_flags", 0xDC, 4),
        ("selector", 0xEA, 2),
        ("action_id", 0xEC, 2),
        ("row_subindex", 0xF7, 1),
    ):
        try:
            raw = client.read_mem(pointer + offset, size)
            fields[name] = hex(int.from_bytes(raw, "little"))
            fields[f"{name}_bytes"] = raw.hex()
        except (OSError, ValueError, RuntimeError) as exc:
            fields[f"{name}_error"] = str(exc)
    return fields


def send_button(pad: PadSeq, command: str) -> None:
    pad.send(f"{command}:1")
    time.sleep(0.06)
    pad.send(f"{command}:0")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--window", type=float, default=0.8)
    ap.add_argument("--transition-input", action="store_true")
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3294")))
    ap.add_argument("--rom", type=pathlib.Path, default=ROM)
    ap.add_argument("--json-output", type=pathlib.Path)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()
    assert_free(args.gdb_port)
    for side in ("P1", "P2"):
        remove_stale_pad(side)

    actions = [("neutral", "NEUTRAL")]
    if args.transition_input:
        actions += [("coin", "BTN_SELECT"), ("start", "BTN_START"),
                    ("start-again", "BTN_START"), ("menu-right", "HAT:RIGHT"),
                    ("menu-confirm", "BTN_NORTH"), ("menu-start", "BTN_START")]
    actions += [("forward", "HAT:RIGHT"), ("back", "HAT:LEFT"),
                ("down", "HAT:DOWN"), ("jump", "HAT:UP"),
                ("close-lk", "BTN_SOUTH"), ("close-lp", "BTN_NORTH"),
                ("special", "BTN_WEST"), ("heavy-special", "BTN_EAST")]

    children: list[subprocess.Popen] = []
    client = None
    return_breakpoints: set[int] = set()
    pending_returns: dict[int, dict[str, object]] = {}
    result: dict[str, object] = {
        "file": "0004_0000.UNI",
        "savestate_slot": args.slot,
        "breakpoints": [{"address": hex(a), "name": n} for a, n in BREAKPOINTS.items()],
        "scope": "raw Sec17 caller/reader arguments; no gameplay labels promoted",
        "actions": [{"label": label, "command": command} for label, command in actions],
        "events": [],
    }
    try:
        child_output = subprocess.DEVNULL if args.quiet else None
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD_DAEMON), side], cwd=DEBUGGER,
                start_new_session=True, stdout=child_output, stderr=child_output))
            time.sleep(0.2)
        config = ("config:Debug.GDBEnabled=yes,"
                  "config:Debug.GDBWaitForConnection=no,"
                  "config:Dreamcast.AutoLoadState=yes,"
                  f"config:Dreamcast.SavestateSlot={args.slot},"
                  f"config:Debug.GDBPort={args.gdb_port}")
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(args.rom)],
            cwd=DEBUGGER, start_new_session=True,
            stdout=child_output, stderr=child_output))
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.cont()
        time.sleep(0.4)
        client.interrupt()
        for address in BREAKPOINTS:
            client.insert_exec_breakpoint(address)
        pad = PadSeq("P1")
        pad.send("HAT:NEUTRAL")
        client.cont()
        events: list[dict[str, object]] = result["events"]  # type: ignore[assignment]
        for label, command in actions:
            if command.startswith("BTN_"):
                send_button(pad, command)
            else:
                pad.send(command)
            deadline = time.monotonic() + args.window
            while time.monotonic() < deadline:
                try:
                    reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
                except (TimeoutError, socket.timeout):
                    break
                if not reply or not reply.startswith("S"):
                    break
                regs = client.read_regs()
                pc = regs[16]
                event: dict[str, object] = {
                    "action": label,
                    "pc": hex(pc),
                    "name": BREAKPOINTS.get(pc, "unknown"),
                    "r0_r7": [hex(value) for value in regs[:8]],
                }
                if pc in pending_returns:
                    event["name"] = "uni_sec17_read_signed_byte_return"
                    event["return"] = {
                        "pr": hex(pc),
                        "r0": hex(regs[0]),
                        "r1": hex(regs[1]),
                        "entry": pending_returns.pop(pc),
                    }
                    try:
                        client.remove_exec_breakpoint(pc)
                    except Exception:
                        pass
                    return_breakpoints.discard(pc)
                elif pc in CALL_SITES:
                    event["callsite_registers"] = {
                        "r4": hex(regs[4]), "r5": hex(regs[5]),
                        "r6": hex(regs[6]), "r7": hex(regs[7]),
                    }
                    event["callsite_object"] = read_object_fields(client, regs[4])
                elif pc == CALLER:
                    event["caller"] = read_object_fields(client, regs[4])
                elif pc == READER:
                    reader_args = {
                        "mode_candidate_r3": hex(regs[3]),
                        "r4": hex(regs[4]), "r5": hex(regs[5]),
                        "r6": hex(regs[6]), "r7": hex(regs[7]),
                    }
                    event["reader_args"] = reader_args
                    return_pc = regs[17]
                    if valid_ram(return_pc) and return_pc not in return_breakpoints:
                        pending_returns[return_pc] = {
                            "action": label,
                            "mode_candidate_r3": hex(regs[3]),
                            "reader_args": reader_args,
                        }
                        client.insert_exec_breakpoint(return_pc)
                        return_breakpoints.add(return_pc)
                events.append(event)
                client.step()
                client.cont()
            pad.send("NEUTRAL")
        client.interrupt()
        result["event_count"] = len(events)
        encoded = json.dumps(result, indent=2)
        print(encoded)
        if args.json_output:
            args.json_output.write_text(encoded + "\n", encoding="utf-8")
        return 0
    finally:
        if client is not None:
            for address in return_breakpoints:
                try:
                    client.remove_exec_breakpoint(address)
                except Exception:
                    pass
            for address in BREAKPOINTS:
                try:
                    client.remove_exec_breakpoint(address)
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
