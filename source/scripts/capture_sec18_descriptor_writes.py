#!/usr/bin/env python3
"""Capture CPU stores to the runtime descriptor fields used by Sec18.

The GDB connection is held before AutoLoadState so writes performed while the
savestate is restored are not missed.  This is deliberately a raw producer
trace: a store to a descriptor field is not assigned gameplay meaning here.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import socket
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
TARGETS = {
    "P1": 0x8C196D3C + 0xDC,
    "P2": 0x8C19978C + 0xDC,
    "upstream_r4_0": 0x8C1966FC + 0xDC,
    "upstream_r4_1": 0x8C19914C + 0xDC,
    "sec18_global": 0x8C35AB38,
}
sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--gdb-port", type=int, default=3311)
    ap.add_argument("--settle", type=float, default=2.0)
    ap.add_argument("--timeout", type=float, default=25.0)
    ap.add_argument("--rom", type=pathlib.Path, default=ROM)
    ap.add_argument("--quiet", action="store_true")
    ap.add_argument("--json-output", type=pathlib.Path)
    args = ap.parse_args()

    config = ",".join((
        "config:Debug.GDBEnabled=yes",
        "config:Debug.GDBWaitForConnection=yes",
        "config:Dreamcast.AutoLoadState=yes",
        f"config:Dreamcast.SavestateSlot={args.slot}",
        f"config:Debug.GDBPort={args.gdb_port}",
    ))
    output = subprocess.DEVNULL if args.quiet else None
    child = subprocess.Popen(
        [str(DEBUGGER / "flycast-gdb"), "-config", config, str(args.rom)],
        cwd=DEBUGGER, start_new_session=True, stdout=output, stderr=output,
    )
    client = None
    armed: list[tuple[str, int]] = []
    events: list[dict[str, object]] = []
    try:
        if args.settle:
            time.sleep(args.settle)
        deadline = time.monotonic() + 20.0
        while True:
            try:
                with socket.create_connection(("127.0.0.1", args.gdb_port), timeout=0.25):
                    break
            except OSError:
                if time.monotonic() >= deadline:
                    raise TimeoutError(f"GDB {args.gdb_port} no abrió en 20 s")
                time.sleep(0.05)
        client = GdbClient(port=args.gdb_port)
        for name, address in TARGETS.items():
            client.insert_write_watch(address, 4)
            armed.append((name, address))
        client.cont()
        deadline = time.monotonic() + args.timeout
        while time.monotonic() < deadline:
            try:
                reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
            except Exception:
                break
            if not reply or not reply.startswith("S"):
                break
            regs = client.read_regs()
            values = {
                name: hex(int.from_bytes(client.read_mem(address, 4), "little"))
                for name, address in armed
            }
            events.append({
                "pc": hex(client.read_pc()),
                "r0_r7": [hex(value) for value in regs[:8]],
                "values": values,
            })
            for _, address in armed:
                client.remove_write_watch(address, 4)
            client.step()
            for _, address in armed:
                client.insert_write_watch(address, 4)
            client.cont()
        result = {
            "slot": args.slot,
            "targets": {name: hex(address) for name, address in TARGETS.items()},
            "scope": "CPU stores before and during savestate autoload",
            "events": events,
        }
        encoded = json.dumps(result, indent=2)
        print(encoded)
        if args.json_output:
            args.json_output.write_text(encoded + "\n", encoding="utf-8")
        return 0
    finally:
        if client is not None:
            for _, address in armed:
                try:
                    client.remove_write_watch(address, 4)
                except Exception:
                    pass
            try:
                client.cont()
            except Exception:
                pass
            client.close()
        child.terminate()
        try:
            child.wait(timeout=2)
        except subprocess.TimeoutExpired:
            child.kill()


if __name__ == "__main__":
    raise SystemExit(main())
