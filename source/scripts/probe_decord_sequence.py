#!/usr/bin/env python3
"""Registra varias ejecuciones consecutivas de DECORD_TASK en Flycast."""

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


def capture_hit(client: GdbClient) -> dict[str, object]:
    regs = client.read_regs()
    task = regs[4]
    task_bytes = client.read_mem(task, 0x20)
    param = int.from_bytes(client.read_mem(task + 0x10, 4), "little")
    record: dict[str, object] = {
        "pc": hex(regs[16]),
        "task": hex(task),
        "task_bytes": task_bytes.hex(),
        "param2": hex(param),
    }
    if not param:
        return record
    param_bytes = client.read_mem(param, 0x20)
    size = int.from_bytes(param_bytes[4:8], "little")
    source = int.from_bytes(param_bytes[8:12], "little")
    output = int.from_bytes(param_bytes[12:16], "little")
    record.update({
        "param2_bytes": param_bytes.hex(),
        "size": size,
        "source": hex(source),
        "output": hex(output),
        "stream_prefix": client.read_mem(source - 4, 0x80).hex(),
    })
    return record


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--duration", type=float, default=90.0)
    ap.add_argument("--hits", type=int, default=8)
    ap.add_argument("--output", type=pathlib.Path, default=None)
    ap.add_argument("--dump-dir", type=pathlib.Path, default=None)
    args = ap.parse_args()
    out_path = args.output or pathlib.Path(
        f"/tmp/decord_sequence_{time.strftime('%Y%m%d_%H%M%S')}.json"
    )
    proc = subprocess.Popen(
        [str(DEBUGGER / "flycast-gdb"), "-config",
         "config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,"
         "config:Dreamcast.AutoLoadState=no", str(ROM)],
        cwd=DEBUGGER, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        start_new_session=True,
    )
    result: dict[str, object] = {"entry": hex(ENTRY), "hits": []}
    client = None
    try:
        wait_gdb(15.0)
        client = GdbClient()
        deadline = time.monotonic() + args.duration
        while len(result["hits"]) < args.hits and time.monotonic() < deadline:
            client.insert_exec_breakpoint(ENTRY)
            remaining = max(0.2, deadline - time.monotonic())
            client.cont()
            try:
                stop = client.wait_stop(timeout=remaining)
            except socket.timeout:
                break
            if stop != "S05":
                break
            record = capture_hit(client)
            client.remove_exec_breakpoint(ENTRY)
            client.cont()
            time.sleep(0.25)
            client.interrupt()
            if "output" in record:
                output = int(record["output"], 16)
                size = int(record.get("size", 0))
                record["output_prefix"] = client.read_mem(
                    output, min(0x40, size + 0x20)
                ).hex()
                if args.dump_dir is not None:
                    args.dump_dir.mkdir(parents=True, exist_ok=True)
                    dump = client.read_mem(output, size)
                    dump_path = args.dump_dir / f"hit_{len(result['hits']):02d}_{size}.bin"
                    dump_path.write_bytes(dump)
                    record["output_dump"] = str(dump_path)
            result["hits"].append(record)
    finally:
        if client is not None:
            try:
                client.close()
            except OSError:
                pass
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
