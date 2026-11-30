#!/usr/bin/env python3
"""Intenta llegar a Player Select desde boot y captura recursos/paletas."""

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
DECORD = 0x8C0EC3DC
PALETTE_FLUSH = 0x8C026B18
PALETTE_SHADOW = 0x8C149228
PVR_PALETTE_RAM = 0xA05F9000

sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(DEBUGGER))
from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402


def wait_gdb(timeout: float = 15.0) -> None:
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        try:
            with socket.create_connection(("127.0.0.1", 3263), timeout=0.3):
                return
        except OSError:
            time.sleep(0.2)
    raise TimeoutError("GDB no abrió el puerto 3263")


def drive_menu(stop: threading.Event) -> None:
    """Secuencia prudente: coin/start y algunas confirmaciones de menú."""
    try:
        p = PadSeq("P1")
        for delay, command in (
            (1.0, "BTN_SELECT:1"), (0.08, "BTN_SELECT:0"),
            (0.5, "BTN_START:1"), (0.08, "BTN_START:0"),
            (3.0, "BTN_START:1"), (0.08, "BTN_START:0"),
            # En el mapping arcade del pad virtual, A=índice 2=BTN_NORTH.
            (2.0, "BTN_NORTH:1"), (0.08, "BTN_NORTH:0"),
            (1.0, "BTN_START:1"), (0.08, "BTN_START:0"),
            (2.0, "HAT:RIGHT"), (0.25, "HAT:NEUTRAL"),
            (0.5, "BTN_NORTH:1"), (0.08, "BTN_NORTH:0"),
        ):
            if stop.wait(delay):
                break
            p.send(command)
        p.close()
    except OSError:
        # El informe conserva la captura aunque el backend de input no esté
        # disponible en una instalación sin /dev/uinput.
        return


def capture(client: GdbClient, address: int) -> dict[str, object]:
    regs = client.read_regs()
    row: dict[str, object] = {"pc": hex(address)}
    if address == PALETTE_FLUSH:
        row["palette_shadow"] = client.read_mem(PALETTE_SHADOW, 0x4000).hex()
        row["pvr_palette_ram"] = client.read_mem(PVR_PALETTE_RAM, 0x1000).hex()
        return row
    task = regs[4]
    param = int.from_bytes(client.read_mem(task + 0x10, 4), "little")
    row["task"] = hex(task)
    row["param"] = hex(param)
    if not param:
        return row
    raw = client.read_mem(param, 0x10)
    size = int.from_bytes(raw[4:8], "little")
    source = int.from_bytes(raw[8:12], "little")
    row.update({"size": size, "source": hex(source),
                "input_prefix": client.read_mem(max(0, source - 4), 0x30).hex()})
    return row


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--duration", type=float, default=45.0)
    ap.add_argument("--output", type=pathlib.Path, default=pathlib.Path("/tmp/ps_runtime.json"))
    args = ap.parse_args()
    children: list[subprocess.Popen[bytes]] = []
    client = None
    stop = threading.Event()
    result: dict[str, object] = {"hits": [], "breakpoints": [hex(DECORD), hex(PALETTE_FLUSH)]}
    try:
        for side in ("P1", "P2"):
            children.append(subprocess.Popen([sys.executable, str(PAD), side], cwd=DEBUGGER,
                                             start_new_session=True, stdout=subprocess.DEVNULL,
                                             stderr=subprocess.DEVNULL))
            time.sleep(0.2)
        config = ("config:Debug.GDBEnabled=yes,"
                  "config:Debug.GDBWaitForConnection=no,"
                  "config:Dreamcast.AutoLoadState=no")
        children.append(subprocess.Popen([str(DEBUGGER / "flycast-gdb"), "-config", config, str(ROM)],
                                         cwd=DEBUGGER, start_new_session=True,
                                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
        wait_gdb()
        time.sleep(2.0)
        client = GdbClient()
        client.insert_exec_breakpoint(DECORD)
        client.insert_exec_breakpoint(PALETTE_FLUSH)
        threading.Thread(target=drive_menu, args=(stop,), daemon=True).start()
        deadline = time.monotonic() + args.duration
        while time.monotonic() < deadline:
            client.cont()
            try:
                reply = client.wait_stop(timeout=max(0.5, deadline - time.monotonic()))
            except socket.timeout:
                break
            if reply != "S05":
                break
            pc = client.read_pc() & 0x1FFFFFFF | 0x8C000000
            if pc not in (DECORD, PALETTE_FLUSH):
                continue
            row = capture(client, pc)
            result["hits"].append(row)
            client.remove_exec_breakpoint(pc)
            if pc == PALETTE_FLUSH:
                # El flush corre prácticamente cada frame; dejarlo armado
                # monopoliza la sonda y oculta DECORD_TASK. Conservamos una
                # muestra para conocer la tabla sombra y lo desarmamos.
                result["palette_sampled_once"] = True
            client.cont()
            # El mismo directorio puede ser consultado en cada frame. Darle
            # tiempo al consumidor y a la secuencia de pads evita que el
            # breakpoint capture el mismo warning indefinidamente.
            time.sleep(0.25)
            client.interrupt()
            if pc != PALETTE_FLUSH:
                client.insert_exec_breakpoint(pc)
    finally:
        stop.set()
        if client is not None:
            for address in (DECORD, PALETTE_FLUSH):
                try:
                    client.remove_exec_breakpoint(address)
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
