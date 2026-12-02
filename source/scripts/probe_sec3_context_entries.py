#!/usr/bin/env python3
"""Capture the two Ghidra callers that feed the direct Sec3 getter.

Both callers dispatch through function-pointer tables, so a static search for
``bsr 0x8C0BCA26`` cannot see them.  Their entry arguments retain the useful
context:

* 0x8C0B6388: descriptor selector, Sec1 subindex and Sec1 word[0].
* 0x8C0B6440: descriptor selector, Sec3/context subindex and mode.

The direct getter breakpoint is included as an ordering marker.  Records are
kept raw; a subindex is not promoted to a gameplay name here.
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
P2_TEAM = 0x8C27CD4C
P1_PLAYER = 0x8C196D3C
P2_PLAYER = 0x8C19978C
INTERPRETER = 0x8C0BA950
SEC1_EVENT_BUILDER = 0x8C0BB05C
RUNTIME_UPDATE_DISPATCH = 0x8C0B9234
CONTEXT_GATE_WATCHES = {
    P1_PLAYER + 0x490: "P1_object+0x490",
    P1_PLAYER + 0x49C: "P1_object+0x49C",
    P2_PLAYER + 0x490: "P2_object+0x490",
    P2_PLAYER + 0x49C: "P2_object+0x49C",
}
CONTEXT_GATE_ROUTE_BREAKPOINTS = {
    0x8C06E6D4: "context_gate_classifier_call",
    0x8C06E6D8: "context_gate_classifier_result",
    0x8C06E708: "context_gate_clear_bit_02_store",
    0x8C06E71A: "context_gate_set_bit_02_store",
}
BREAKPOINTS = {
    0x8C0B6388: "uni_descriptor_context_classify",
    0x8C0B6440: "uni_descriptor_context_resolve",
    0x8C0BCA26: "uni_descriptor_select_sec3_base",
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


def wait_for_port(port: int, timeout: float = 20.0) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=0.3):
                return
        except OSError:
            time.sleep(0.1)
    raise TimeoutError(f"GDB {port} no abrió en {timeout:g}s")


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


def action_sequence(transition_input: bool,
                    combat_inputs: bool = False) -> list[tuple[str, str]]:
    actions = [("neutral", "NEUTRAL")]
    if transition_input:
        actions += [("coin", "BTN_SELECT"), ("start", "BTN_START"),
                    ("start-again", "BTN_START"),
                    ("menu-right", "HAT:RIGHT"), ("menu-left", "HAT:LEFT"),
                    ("menu-confirm", "BTN_NORTH"),
                    ("menu-confirm-start", "BTN_START")]
    actions += [("forward", "HAT:RIGHT"), ("back", "HAT:LEFT"),
                ("down", "HAT:DOWN"), ("jump", "HAT:UP"),
                ("close-lk", "BTN_SOUTH"), ("close-lp", "BTN_NORTH"),
                ("special", "BTN_WEST"), ("heavy-special", "BTN_EAST")]
    if combat_inputs:
        actions += [
            ("walk-back-hold", "WALK_BACK"),
            ("standing-lp", "BTN_NORTH"),
            ("standing-lk", "BTN_SOUTH"),
            ("crouching-lp", "CROUCH_LP"),
            ("crouching-lk", "CROUCH_LK"),
            ("floreal", "FLOREAL"),
            ("messidor", "MESSIDOR"),
            ("jumping-lk", "JUMP_LK"),
        ]
    return actions


def send_action(pad: PadSeq, command: str) -> None:
    if command.startswith("BTN_"):
        pad.send(f"{command}:1")
        time.sleep(0.06)
        pad.send(f"{command}:0")
    elif command == "WALK_BACK":
        pad.send("HAT:LEFT")
        time.sleep(0.55)
        pad.send("HAT:NEUTRAL")
    elif command in ("CROUCH_LP", "CROUCH_LK"):
        pad.send("HAT:DOWN")
        time.sleep(0.15)
        button = "BTN_NORTH" if command.endswith("LP") else "BTN_SOUTH"
        send_action(pad, button)
        pad.send("HAT:NEUTRAL")
    elif command in ("FLOREAL", "MESSIDOR"):
        pad.send("HAT:LEFT" if command == "FLOREAL" else "HAT:RIGHT")
        time.sleep(0.22)
        send_action(pad, "BTN_WEST" if command == "FLOREAL" else "BTN_NORTH")
        pad.send("HAT:NEUTRAL")
    elif command == "JUMP_LK":
        pad.send("HAT:UP")
        time.sleep(0.32)
        send_action(pad, "BTN_SOUTH")
        pad.send("HAT:NEUTRAL")
    else:
        pad.send(command)


def write_position(client: GdbClient, base: int, value: int) -> None:
    payload = struct.pack("<H", value & 0xFFFF)
    for offset in (0x000, 0x00A, 0x00E, 0x012, 0x03C):
        client.write_mem(base + offset, payload)


def read_hex_or_error(client: GdbClient, address: int, size: int = 4) -> str:
    """Read a diagnostic field without aborting while boot has no player."""
    try:
        return client.read_mem(address, size).hex()
    except (OSError, ValueError, RuntimeError) as exc:
        return f"unreadable:{exc}"


def send_tag(pad: PadSeq) -> None:
    pad.send("BTN_SOUTH:1")
    pad.send("BTN_EAST:1")
    time.sleep(0.08)
    pad.send("BTN_SOUTH:0")
    pad.send("BTN_EAST:0")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--no-autoload", action="store_true",
                    help="arranca desde reset y captura boot/attract sin savestate")
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3279")))
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--window", type=float, default=0.8)
    ap.add_argument("--transition-input", action="store_true")
    ap.add_argument("--combat-inputs", action="store_true",
                    help="añade normales, crouch, salto y command normals reales")
    ap.add_argument("--tag-input", action="store_true",
                    help="al final intenta tag-out de P2 con South+East")
    ap.add_argument("--ko-input", action="store_true",
                    help="baja P2 slot 0 a 1 de vida y ejecuta un close-LK")
    ap.add_argument("--watch-interpreter", action="store_true",
                    help="captura entradas del intérprete Sec1 en 0x8C0BA950")
    ap.add_argument("--watch-sec1-pipeline", action="store_true",
                    help="captura dispatcher y builder de la agenda Sec1")
    ap.add_argument("--watch-context-gates", action="store_true",
                    help="vigila escrituras de object+0x490/+0x49C en P1/P2")
    ap.add_argument("--watch-context-gate-route", action="store_true",
                    help="captura el clasificador y las ramas de 0x8C06E348")
    ap.add_argument("--rom", type=pathlib.Path, default=ROM)
    ap.add_argument("--json-output", type=pathlib.Path)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()
    assert_free(args.gdb_port)
    for side in ("P1", "P2"):
        remove_stale_pad(side)
    actions = action_sequence(args.transition_input, args.combat_inputs)
    if args.tag_input:
        actions.append(("tag-p2", "TAG_P2"))
    if args.ko_input:
        actions.append(("ko-close-lk", "KO_CLOSE_LK"))
    children: list[subprocess.Popen] = []
    client = None
    pad = None
    tag_pad = None
    breakpoints = dict(BREAKPOINTS)
    if args.watch_interpreter:
        breakpoints[INTERPRETER] = "uni_script_interpret_entry"
    if args.watch_sec1_pipeline:
        breakpoints[RUNTIME_UPDATE_DISPATCH] = "uni_runtime_update_dispatch"
        breakpoints[SEC1_EVENT_BUILDER] = "uni_sec1_event_builder"
    if args.watch_context_gate_route:
        breakpoints.update(CONTEXT_GATE_ROUTE_BREAKPOINTS)
    result = {
        "file": "0004_0000.UNI",
        "savestate_slot": args.slot,
        "autoload": not args.no_autoload,
        "boot_window_seconds": args.settle if args.no_autoload else None,
        "breakpoints": [{"address": hex(address), "name": name}
                        for address, name in breakpoints.items()],
        "watch_interpreter": args.watch_interpreter,
        "watch_sec1_pipeline": args.watch_sec1_pipeline,
        "watch_context_gates": args.watch_context_gates,
        "watch_context_gate_route": args.watch_context_gate_route,
        "combat_inputs": args.combat_inputs,
        "scope": "bounded entry probe; raw caller arguments and getter ordering",
        "actions": [{"label": label, "command": command}
                    for label, command in actions],
        "events": [],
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
            f"config:Dreamcast.AutoLoadState={'no' if args.no_autoload else 'yes'},"
            f"config:Dreamcast.SavestateSlot={args.slot},"
            f"config:Debug.GDBPort={args.gdb_port}"
        )
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(args.rom)],
            cwd=DEBUGGER, start_new_session=True,
            stdout=child_output, stderr=child_output))
        # In boot mode arm the logical breakpoints as soon as GDB opens; the
        # normal savestate path waits for the state to finish restoring.
        if args.no_autoload:
            wait_for_port(args.gdb_port)
        else:
            time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.cont()
        time.sleep(0.4)
        client.interrupt()
        for address in breakpoints:
            client.insert_exec_breakpoint(address)
        if args.watch_context_gates:
            for address in CONTEXT_GATE_WATCHES:
                client.insert_write_watch(address, 4)
        if args.no_autoload:
            client.cont()
            time.sleep(args.settle)
            client.interrupt()
        pad = PadSeq("P1")
        if args.tag_input:
            tag_pad = PadSeq("P2")
            tag_pad.send("HAT:NEUTRAL")
            for button in ("BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"):
                tag_pad.send(f"{button}:0")
        pad.send("HAT:NEUTRAL")
        client.cont()
        for label, command in actions:
            if command == "TAG_P2":
                send_tag(tag_pad)
            elif command == "KO_CLOSE_LK":
                # P2 team slot 0: health at +0x04, visible health at +0x06.
                health_address = P2_TEAM + 0x150 + 0x04
                visible_health_address = P2_TEAM + 0x150 + 0x06
                client.write_mem(health_address, struct.pack("<H", 1))
                client.write_mem(visible_health_address, struct.pack("<H", 1))
                ko_write = {
                    "health_address": hex(health_address),
                    "visible_health_address": hex(visible_health_address),
                }
                try:
                    ko_write["health_bytes_after_write"] = client.read_mem(
                        health_address, 4).hex()
                except (OSError, ValueError) as exc:
                    ko_write["health_readback_error"] = str(exc)
                player_window = client.read_mem(P2_PLAYER, 0x500)
                opponent_x = struct.unpack_from("<H", player_window, 0)[0]
                player_x = (opponent_x - 48) & 0xFFFF
                write_position(client, P1_PLAYER, player_x)
                ko_write["p1_position"] = hex(player_x)
                ko_write["p2_position"] = hex(opponent_x)
                result["ko_write"] = ko_write
                send_action(pad, "BTN_SOUTH")
            else:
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
                pc = regs[16]
                event = {
                    "action": label,
                    "pc": hex(pc),
                    "name": breakpoints.get(pc, "unknown"),
                    "r4": hex(regs[4]), "r5": hex(regs[5]),
                    "r6": hex(regs[6]), "r7": hex(regs[7]),
                    "entry_registers_r0_r7": [hex(value) for value in regs[:8]],
                }
                if args.watch_context_gates:
                    event["context_gate_values_before_step"] = {
                        name: read_hex_or_error(client, address)
                        for address, name in CONTEXT_GATE_WATCHES.items()
                    }
                if pc in (0x8C0B6388, 0x8C0B6440, INTERPRETER,
                          SEC1_EVENT_BUILDER, RUNTIME_UPDATE_DISPATCH):
                    event["return_pr"] = hex(regs[17])
                if pc in CONTEXT_GATE_ROUTE_BREAKPOINTS:
                    route = {
                        "object_candidate_r3": hex(regs[3]),
                        "r15": hex(regs[15]),
                        "r4": hex(regs[4]),
                        "r5": hex(regs[5]),
                        "r6": hex(regs[6]),
                        "r7": hex(regs[7]),
                    }
                    try:
                        object_ptr = struct.unpack(
                            "<I", client.read_mem(regs[15] + 48, 4))[0]
                        route["object_from_stack_r15_plus_48"] = hex(object_ptr)
                        route["gate_490_before"] = client.read_mem(
                            object_ptr + 0x490, 4).hex()
                        route["gate_49c_before"] = client.read_mem(
                            object_ptr + 0x49C, 4).hex()
                    except (OSError, ValueError, struct.error) as exc:
                        route["object_read_error"] = str(exc)
                    event["context_gate_route"] = {
                        **route,
                    }
                if pc == 0x8C0BCA26:
                    event["selector"] = hex(regs[4] & 0xFFFF)
                    event["return_pr"] = hex(regs[17])
                elif pc == INTERPRETER:
                    event["interpreter_args"] = {
                        "r4": hex(regs[4]),
                        "r5": hex(regs[5]),
                        "r6": hex(regs[6]),
                        "r7": hex(regs[7]),
                    }
                elif pc in (SEC1_EVENT_BUILDER, RUNTIME_UPDATE_DISPATCH):
                    event["sec1_pipeline_args"] = {
                        "r4": hex(regs[4]),
                        "r5": hex(regs[5]),
                        "r6": hex(regs[6]),
                        "r7": hex(regs[7]),
                    }
                result["events"].append(event)
                client.step()
                if args.watch_context_gates:
                    event["context_gate_values_after_step"] = {
                        name: read_hex_or_error(client, address)
                        for address, name in CONTEXT_GATE_WATCHES.items()
                    }
                if pc in CONTEXT_GATE_ROUTE_BREAKPOINTS:
                    route = event.get("context_gate_route", {})
                    object_ptr_text = route.get("object_from_stack_r15_plus_48")
                    if object_ptr_text is not None:
                        object_ptr = int(object_ptr_text, 16)
                        route["gate_490_after"] = read_hex_or_error(
                            client, object_ptr + 0x490)
                        route["gate_49c_after"] = read_hex_or_error(
                            client, object_ptr + 0x49C)
                client.cont()
            pad.send("NEUTRAL")
        client.interrupt()
        result["event_count"] = len(result["events"])
        encoded = json.dumps(result, indent=2)
        print(encoded)
        if args.json_output:
            args.json_output.write_text(encoded + "\n", encoding="utf-8")
        return 0
    finally:
        if pad is not None:
            pad.close()
        if tag_pad is not None:
            tag_pad.close()
        if client is not None:
            if args.watch_context_gates:
                for address in CONTEXT_GATE_WATCHES:
                    try:
                        client.remove_write_watch(address, 4)
                    except Exception:
                        pass
            for address in breakpoints:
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
