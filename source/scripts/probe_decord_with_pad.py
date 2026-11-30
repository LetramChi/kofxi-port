#!/usr/bin/env python3
"""Captura DECORD_TASK mientras avanza boot/menu con el pad virtual."""

from __future__ import annotations

import argparse
import json
import pathlib
import socket
import subprocess
import sys
import threading
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD = DEBUGGER / "virtual_pad_daemon.py"
ENTRY = 0x8C0EC3DC

sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(DEBUGGER))
from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402


def wait_gdb(timeout=15.0):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        try:
            with socket.create_connection(("127.0.0.1", 3263), timeout=0.3):
                return
        except OSError:
            time.sleep(0.2)
    raise TimeoutError("GDB no abrió el puerto 3263")


def drive(stop: threading.Event):
    try:
        pad = PadSeq("P1")
        # BTN_SELECT=coin (D en el mapping arcade), BTN_START=start,
        # BTN_NORTH=A (el mapping virtual usa índice 2 para A).
        sequence = [
            (0.75, "BTN_MODE:1"), (0.15, "BTN_MODE:0"),
            (1.0, "BTN_SELECT:1"), (0.10, "BTN_SELECT:0"),
            (0.50, "BTN_START:1"), (0.10, "BTN_START:0"),
            (3.0, "BTN_START:1"), (0.10, "BTN_START:0"),
            (2.0, "BTN_NORTH:1"), (0.10, "BTN_NORTH:0"),
            (1.0, "BTN_START:1"), (0.10, "BTN_START:0"),
            (2.0, "BTN_NORTH:1"), (0.10, "BTN_NORTH:0"),
            (2.0, "HAT:RIGHT"), (0.35, "HAT:NEUTRAL"),
            (0.50, "BTN_NORTH:1"), (0.10, "BTN_NORTH:0"),
            (1.0, "BTN_START:1"), (0.10, "BTN_START:0"),
        ]
        for delay, command in sequence:
            if stop.wait(delay):
                break
            pad.send(command)
        # Si el primer intento cayó en attract/warning, repetir coin+start
        # permite alcanzar la pantalla de selección sin depender de un timing
        # exacto del boot. Las pulsaciones son breves y no alteran archivos.
        for _ in range(10):
            if stop.wait(1.5):
                break
            pad.send("BTN_SELECT:1")
            pad.send("BTN_SELECT:0")
            if stop.wait(0.25):
                break
            pad.send("BTN_START:1")
            pad.send("BTN_START:0")
        pad.close()
    except OSError:
        return


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--duration", type=float, default=60.0)
    ap.add_argument("--hits", type=int, default=80)
    ap.add_argument("--output", type=pathlib.Path, default=pathlib.Path("/tmp/decord_pad.json"))
    ap.add_argument("--dump-dir", type=pathlib.Path, default=pathlib.Path("/tmp/decord_pad_dumps"))
    ap.add_argument("--autoload-state", action="store_true",
                    help="carga el estado por defecto de Flycast antes de capturar")
    ap.add_argument("--no-input", action="store_true",
                    help="no inicia la secuencia de pad virtual")
    args = ap.parse_args()
    children = []
    client = None
    stop = threading.Event()
    result = {"entry": hex(ENTRY), "hits": []}
    try:
        for side in ("P1", "P2"):
            children.append(subprocess.Popen([sys.executable, str(PAD), side], cwd=DEBUGGER,
                                             start_new_session=True, stdout=subprocess.DEVNULL,
                                             stderr=subprocess.DEVNULL))
            time.sleep(0.2)
        autoload = "yes" if args.autoload_state else "no"
        config = ("config:Debug.GDBEnabled=yes,"
                  "config:Debug.GDBWaitForConnection=no,"
                  f"config:Dreamcast.AutoLoadState={autoload}")
        children.append(subprocess.Popen([str(DEBUGGER / "flycast-gdb"), "-config", config, str(ROM)],
                                         cwd=DEBUGGER, start_new_session=True,
                                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
        wait_gdb()
        time.sleep(2.0)
        client = GdbClient()
        args.dump_dir.mkdir(parents=True, exist_ok=True)
        if not args.no_input:
            threading.Thread(target=drive, args=(stop,), daemon=True).start()
        deadline = time.monotonic() + args.duration
        client.insert_exec_breakpoint(ENTRY)
        while len(result["hits"]) < args.hits and time.monotonic() < deadline:
            client.cont()
            try:
                reply = client.wait_stop(timeout=max(0.5, deadline - time.monotonic()))
            except socket.timeout:
                break
            if reply != "S05":
                break
            regs = client.read_regs()
            task = regs[4]
            param = int.from_bytes(client.read_mem(task + 0x10, 4), "little")
            row = {"pc": hex(regs[16]), "task": hex(task), "param": hex(param)}
            if param:
                raw = client.read_mem(param, 0x10)
                size = int.from_bytes(raw[4:8], "little")
                source = int.from_bytes(raw[8:12], "little")
                output = int.from_bytes(raw[12:16], "little")
                row.update({"size": size, "source": hex(source),
                            "input_prefix": client.read_mem(max(0, source - 4), 0x30).hex()})
                client.remove_exec_breakpoint(ENTRY)
                client.cont()
                time.sleep(0.25)
                client.interrupt()
                dump = client.read_mem(output, size)
                path = args.dump_dir / f"hit_{len(result['hits']):03d}_{size}.bin"
                path.write_bytes(dump)
                row["output_dump"] = str(path)
                row["output_prefix"] = dump[:0x40].hex()
                client.insert_exec_breakpoint(ENTRY)
            result["hits"].append(row)
    finally:
        stop.set()
        if client is not None:
            try:
                client.remove_exec_breakpoint(ENTRY)
            except Exception:
                pass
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
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps({"hits": len(result["hits"]), "output": str(args.output)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
