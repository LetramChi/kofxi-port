#!/usr/bin/env python3
"""Probe direct runtime reads from each Ash Sec3 subtable.

The probe deliberately watches one subtable at a time.  The GDB extension
reports the reader PC but not the watched address, so serializing the watches
keeps a hit attributable to one Sec3 index. By default it covers the whole
subtable in adjacent ranges; ``--base-only`` is available for a quick probe.
A missing hit is only a bounded negative for the selected savestate/actions;
it is not a global absence claim.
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
ASH = 0x8C196D3C
ASH_UNI = ROOT / "fs_extracted/0004_0000.UNI"
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(DEBUGGER))

from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from pal_uni_parser import UNIFile  # noqa: E402


def parse_int(value: str) -> int:
    return int(value, 0)


def sec3_offsets(data: bytes) -> list[int]:
    """Return payload offsets before Sec3's 0xffff directory terminator."""
    offsets = []
    for offset in range(0, len(data) - 1, 2):
        value = int.from_bytes(data[offset:offset + 2], "little")
        if value == 0xFFFF:
            break
        offsets.append(value)
    if len(offsets) != 12:
        raise ValueError(f"se esperaban 12 subtablas Sec3, se obtuvieron {len(offsets)}")
    if any(left >= right for left, right in zip(offsets, offsets[1:])):
        raise ValueError("directorio Sec3 no monótono")
    if any(value >= len(data) for value in offsets):
        raise ValueError("offset Sec3 fuera de la sección")
    return offsets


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


def action_sequence() -> list[tuple[str, str]]:
    return [
        ("neutral", "NEUTRAL"),
        ("forward", "HAT:RIGHT"),
        ("back", "HAT:LEFT"),
        ("down", "HAT:DOWN"),
        ("jump", "HAT:UP"),
        ("close-lk", "BTN_SOUTH"),
        ("close-lp", "BTN_NORTH"),
        ("special", "BTN_WEST"),
        ("heavy-special", "BTN_EAST"),
    ]


def press(pad: PadSeq, command: str) -> None:
    if command.startswith("BTN_"):
        pad.send(f"{command}:1")
        time.sleep(0.06)
        pad.send(f"{command}:0")
    else:
        pad.send(command)


def watch_ranges(address: int, length: int, base_only: bool) -> list[tuple[int, int]]:
    """Split a payload into ranges accepted by the patched GDB server.

    Its packet parser intentionally accepts a one-digit length, so nine bytes
    is the largest single range.  The ranges are adjacent and cover the whole
    payload when ``base_only`` is false.
    """
    if base_only:
        return [(address, min(4, length))]
    ranges = []
    offset = 0
    while offset < length:
        chunk = min(9, length - offset)
        ranges.append((address + offset, chunk))
        offset += chunk
    return ranges


def capture_entry(client: GdbClient, pad: PadSeq, address: int,
                  length: int, window: float, timeout: float,
                  base_only: bool) -> list[dict]:
    watches = watch_ranges(address, length, base_only)
    for watch_address, watch_length in watches:
        client.insert_read_watch(watch_address, watch_length)
    hits = []
    try:
        pad.send("HAT:NEUTRAL")
        client.cont()
        for label, command in action_sequence():
            press(pad, command)
            deadline = time.monotonic() + window
            while time.monotonic() < deadline:
                try:
                    reply = client.wait_stop(
                        timeout=max(0.05, deadline - time.monotonic()))
                except (TimeoutError, socket.timeout):
                    break
                if not reply.startswith("S"):
                    break
                regs = client.read_regs()
                hits.append({
                    "action": label,
                    "pc": hex(regs[16]),
                    "registers_r0_r7": [hex(value) for value in regs[:8]],
                })
                for watch_address, watch_length in watches:
                    client.remove_read_watch(watch_address, watch_length)
                client.step()
                for watch_address, watch_length in watches:
                    client.insert_read_watch(watch_address, watch_length)
                client.cont()
            pad.send("NEUTRAL")
        client.interrupt()
    finally:
        try:
            for watch_address, watch_length in watches:
                client.remove_read_watch(watch_address, watch_length)
        except Exception:
            pass
    return hits


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3276")))
    ap.add_argument("--rom", type=pathlib.Path, default=ROM)
    ap.add_argument("--entries", default="0,1,2,3,4,5,6,7,8,9,10,11")
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--window", type=float, default=0.45)
    ap.add_argument("--base-only", action="store_true",
                    help="vigila sólo los primeros 4 bytes (más rápido, menos exhaustivo)")
    ap.add_argument("--json-output", type=pathlib.Path)
    args = ap.parse_args()

    uni = UNIFile.parse(ASH_UNI.read_bytes())
    offsets = sec3_offsets(uni.sections[3].data)
    entries = [parse_int(value) for value in args.entries.split(",") if value]
    if any(entry < 0 or entry >= len(offsets) for entry in entries):
        raise ValueError(f"entrada Sec3 fuera de rango: {entries}")
    assert_free(args.gdb_port)
    for side in ("P1", "P2"):
        remove_stale_pad(side)

    children: list[subprocess.Popen] = []
    client = None
    pad = None
    result = {
        "file": ASH_UNI.name,
        "section": 3,
        "savestate_slot": args.slot,
        "entries": {},
        "scope": "bounded runtime read probe; one watchpoint per entry",
    }
    try:
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD_DAEMON), side], cwd=DEBUGGER,
                start_new_session=True, stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL))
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
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.cont()
        time.sleep(0.4)
        client.interrupt()
        ranges = locate_sections(client, str(ASH_UNI), ASH)
        sec3_base = ranges[3][0]
        pad = PadSeq("P1")
        for entry in entries:
            address = sec3_base + offsets[entry]
            end = offsets[entry + 1] if entry + 1 < len(offsets) else len(uni.sections[3].data)
            length = end - offsets[entry]
            hits = capture_entry(client, pad, address, length, args.window,
                                 15.0, args.base_only)
            result["entries"][str(entry)] = {
                "file_offset": hex(offsets[entry]),
                "runtime_address": hex(address),
                "file_bytes": uni.sections[3].data[offsets[entry]:
                                                   offsets[entry] + 16].hex(),
                "watched_length": min(4, length) if args.base_only else length,
                "watch_scope": "base-only" if args.base_only else "full-subtable",
                "hits": hits,
            }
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
