#!/usr/bin/env python3
"""Watch reads of Character Descriptor entry ``+0x24`` in Flycast.

This is intentionally independent of the historical 0x8C0BCF20 route.  The
descriptor entry is located from the live Sec1 pointer, then the candidate
Sec3 field is watched while the same bounded action sequence used by the Sec3
payload probe runs.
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
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(DEBUGGER))

from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import (  # noqa: E402
    find_descriptor_table_entry,
    locate_sections,
)
from pad_seq import PadSeq  # noqa: E402
from probe_sec3_reads import action_sequence, assert_free, press, remove_stale_pad  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3281")))
    ap.add_argument("--rom", type=pathlib.Path, default=ROM)
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--window", type=float, default=0.45)
    ap.add_argument("--json-output", type=pathlib.Path)
    args = ap.parse_args()

    assert_free(args.gdb_port)
    for side in ("P1", "P2"):
        remove_stale_pad(side)
    children: list[subprocess.Popen] = []
    client = None
    pad = None
    result = {
        "file": ASH_UNI.name,
        "field": "character_descriptor+0x24",
        "savestate_slot": args.slot,
        "hits": [],
        "scope": "bounded runtime read probe; descriptor entry located from live Sec1 pointer",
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
        descriptor = find_descriptor_table_entry(client, ranges)
        result["section_ranges"] = {str(key): [hex(value) for value in pair]
                                    for key, pair in ranges.items()}
        result["descriptor_entry"] = hex(descriptor) if descriptor else None
        if descriptor is None:
            return 2
        field_address = descriptor + 0x24
        result["field_address"] = hex(field_address)
        client.insert_read_watch(field_address, 4)
        pad = PadSeq("P1")
        try:
            pad.send("HAT:NEUTRAL")
            client.cont()
            for label, command in action_sequence():
                press(pad, command)
                deadline = time.monotonic() + args.window
                while time.monotonic() < deadline:
                    try:
                        reply = client.wait_stop(
                            timeout=max(0.05, deadline - time.monotonic()))
                    except (TimeoutError, socket.timeout):
                        break
                    if not reply.startswith("S"):
                        break
                    regs = client.read_regs()
                    result["hits"].append({
                        "action": label,
                        "pc": hex(regs[16]),
                        "registers_r0_r7": [hex(value) for value in regs[:8]],
                    })
                    client.step()
                    client.cont()
                pad.send("NEUTRAL")
            client.interrupt()
        finally:
            client.remove_read_watch(field_address, 4)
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
