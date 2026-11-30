#!/usr/bin/env python3
"""Observa si Flycast ejecuta el entrypoint real de DECORD_TASK."""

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
PORT = 3263
ENTRY = 0x8C0EC3DC

sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


def wait_gdb(timeout: float) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", PORT), timeout=0.3):
                return
        except OSError:
            time.sleep(0.2)
    raise TimeoutError("GDB no abrió el puerto 3263")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--duration", type=float, default=60.0)
    ap.add_argument("--slot", type=int, default=None)
    ap.add_argument("--output", type=pathlib.Path, default=None)
    args = ap.parse_args()
    out_path = args.output or pathlib.Path(
        f"/tmp/decord_runtime_{time.strftime('%Y%m%d_%H%M%S')}.json"
    )

    config = [
        "config:Debug.GDBEnabled=yes",
        "config:Debug.GDBWaitForConnection=no",
        f"config:Dreamcast.AutoLoadState={'yes' if args.slot is not None else 'no'}",
    ]
    if args.slot is not None:
        config.append(f"config:Dreamcast.SavestateSlot={args.slot}")
    proc = subprocess.Popen(
        [str(DEBUGGER / "flycast-gdb"), "-config", ",".join(config), str(ROM)],
        cwd=DEBUGGER,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        start_new_session=True,
    )
    result: dict[str, object] = {
        "entry": hex(ENTRY),
        "duration": args.duration,
        "slot": args.slot,
        "hit": False,
    }
    try:
        wait_gdb(15.0)
        client = GdbClient()
        client.insert_exec_breakpoint(ENTRY)
        client.cont()
        try:
            stop = client.wait_stop(timeout=args.duration)
        except socket.timeout:
            stop = "timeout"
        result["stop"] = stop
        if stop != "timeout":
            regs = client.read_regs()
            task = regs[4]
            result["hit"] = True
            result["pc"] = hex(regs[16])
            result["r4_task"] = hex(task)
            result["task_bytes"] = client.read_mem(task, 0x20).hex()
            param = int.from_bytes(client.read_mem(task + 0x10, 4), "little")
            result["task_param2"] = hex(param)
            if param:
                param_bytes = client.read_mem(param, 0x20)
                result["param2_bytes"] = param_bytes.hex()
                size = int.from_bytes(param_bytes[4:8], "little")
                source = int.from_bytes(param_bytes[8:12], "little")
                output = int.from_bytes(param_bytes[12:16], "little")
                result["declared_size"] = size
                result["source"] = hex(source)
                result["output"] = hex(output)
                result["source_header_and_stream"] = client.read_mem(
                    source - 4, min(0x80, size + 4)
                ).hex()
                result["output_before_decode"] = client.read_mem(
                    output, min(0x40, size + 0x20)
                ).hex()
        client.remove_exec_breakpoint(ENTRY)
        if result.get("hit") and param:
            client.cont()
            time.sleep(0.5)
            client.interrupt()
            result["output_after_decode"] = client.read_mem(
                output, min(0x80, size + 0x20)
            ).hex()
        client.close()
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
    out_path.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))
    print(f"saved={out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
