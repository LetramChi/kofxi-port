#!/usr/bin/env python3
"""Watch Sec18 candidate records while Flycast restores a savestate.

This intentionally connects with GDBWaitForConnection before AutoLoadState.
It tests whether the runtime section is populated by CPU stores during state
restore; absence of hits does not exclude DMA or a pre-existing save-state
copy.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = ROOT / "kofxi.zip"
sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402

DEFAULT_OFFSETS = {0: 0xB8C, 1: 0xB94, 8: 0xBCC, 15: 0xC04}


def parse_entries(value: str) -> list[int]:
    return [int(part, 0) for part in value.split(",") if part]


def capture(args: argparse.Namespace) -> dict:
    children = []
    client = None
    watches: list[tuple[int, int]] = []
    events = []
    try:
        config = ",".join((
            "config:Debug.GDBEnabled=yes",
            "config:Debug.GDBWaitForConnection=yes",
            "config:Dreamcast.AutoLoadState=yes",
            f"config:Dreamcast.SavestateSlot={args.slot}",
            f"config:Debug.GDBPort={args.gdb_port}",
        ))
        output = subprocess.DEVNULL if args.quiet else None
        children.append(subprocess.Popen(
            [str(DEBUGGER / "flycast-gdb"), "-config", config, str(args.rom)],
            cwd=DEBUGGER, start_new_session=True,
            stdout=output, stderr=output,
        ))
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        for index in args.entries:
            address = args.base + args.offsets[index]
            client.insert_write_watch(address, 4)
            watches.append((index, address))
        client.cont()
        deadline = time.monotonic() + args.timeout
        while time.monotonic() < deadline and len(events) < args.count:
            try:
                reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
            except Exception:
                break
            if not reply.startswith("S"):
                break
            regs = client.read_regs()
            values = {str(index): int.from_bytes(client.read_mem(address, 4), "little")
                      for index, address in watches}
            event = {
                "ordinal": len(events),
                "pc": hex(client.read_pc()),
                "registers_r0_r7": regs[:8],
                "values": values,
            }
            events.append(event)
            for _, address in watches:
                client.remove_write_watch(address, 4)
            client.step()
            for _, address in watches:
                client.insert_write_watch(address, 4)
            client.cont()
    finally:
        if client is not None:
            for _, address in watches:
                try:
                    client.remove_write_watch(address, 4)
                except Exception:
                    pass
            try:
                client.cont()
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
    return {
        "slot": args.slot,
        "base": hex(args.base),
        "entries": {str(i): hex(args.base + args.offsets[i]) for i in args.entries},
        "events": events,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--slot", type=int, default=3)
    parser.add_argument("--gdb-port", type=int, default=3276)
    parser.add_argument("--base", type=lambda value: int(value, 0), required=True)
    parser.add_argument("--entries", type=parse_entries, default=[0, 1, 8, 15])
    parser.add_argument("--count", type=int, default=32)
    parser.add_argument("--timeout", type=float, default=20.0)
    parser.add_argument("--settle", type=float, default=1.0)
    parser.add_argument("--rom", type=pathlib.Path, default=ROM)
    parser.add_argument("--quiet", action="store_true")
    parser.add_argument("--json-output", type=pathlib.Path)
    args = parser.parse_args()
    args.offsets = DEFAULT_OFFSETS
    unknown = [index for index in args.entries if index not in args.offsets]
    if unknown:
        parser.error(f"entries no soportadas: {unknown}")
    result = capture(args)
    encoded = json.dumps(result, indent=2)
    print(encoded)
    if args.json_output:
        args.json_output.write_text(encoded + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
