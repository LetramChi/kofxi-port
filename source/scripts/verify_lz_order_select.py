#!/usr/bin/env python3
"""Combina el hallazgo de scripts/leader_select_probe.py (SavestateSlot=1
deja el juego en Order Select; confirmar el orden de equipo dispara la
transicion de carga de stage) con el breakpoint validado en runtime
(0x8C024208, dispatch por bit "comprimido" - ver docs/research/rom/pk-lz-pal.md)
para ver si una transicion REAL de partida sí toca el camino de recursos
comprimidos, a diferencia de boot+attract (confirmado que no lo toca en
6 min reales via el mismo breakpoint).

Uso:
    python3 scripts/verify_lz_order_select.py
    python3 scripts/verify_lz_order_select.py --settle 60 --order ACB
"""
from __future__ import annotations

import argparse
import pathlib
import socket
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
GDB_PORT = 3263
TARGET_BP = 0x8C024208
ORDER_BUTTONS = {"A": "BTN_NORTH", "B": "BTN_SOUTH", "C": "BTN_WEST"}

sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


def log(msg: str) -> None:
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)


def wait_gdb(timeout: float = 15.0) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", GDB_PORT), timeout=0.3):
                return
        except OSError:
            time.sleep(0.2)
    raise TimeoutError("GDB no abrio el puerto 3263 a tiempo")


def send_pad(player: str, *args: str) -> None:
    subprocess.run([sys.executable, "pad.py", player, *args],
                    cwd=DEBUGGER, check=True)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                  formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--slot", type=int, default=1,
                    help="SavestateSlot en Order Select (default: 1)")
    ap.add_argument("--order", default="ABC",
                    choices=tuple("".join(p) for p in
                                  __import__("itertools").permutations("ABC")),
                    help="orden de equipo a confirmar (default: ABC)")
    ap.add_argument("--pad-player", default="P1", choices=("P1", "P2"))
    ap.add_argument("--startup-wait", type=float, default=6.0,
                    help="segundos tras abrir GDB para que cargue el state")
    ap.add_argument("--settle", type=float, default=45.0,
                    help="segundos a esperar el breakpoint tras confirmar "
                         "el orden (default: 45)")
    args = ap.parse_args()

    other_player = "P2" if args.pad_player == "P1" else "P1"
    procs: list[subprocess.Popen] = []
    hit = False
    try:
        for player in ("P1", "P2"):
            procs.append(subprocess.Popen(
                [sys.executable, "virtual_pad_daemon.py", player],
                cwd=DEBUGGER, start_new_session=True))
        procs.append(subprocess.Popen(
            [sys.executable, "reporter_service.py"],
            cwd=DEBUGGER, start_new_session=True))

        fly_cmd = [str(DEBUGGER / "flycast-gdb"), "-config",
                   "config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,"
                   f"config:Dreamcast.AutoLoadState=yes,config:Dreamcast.SavestateSlot={args.slot}",
                   str(ROM)]
        log(f"lanzando flycast-gdb (slot={args.slot}, Order Select)")
        fly_proc = subprocess.Popen(fly_cmd, cwd=DEBUGGER, start_new_session=True,
                                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        procs.append(fly_proc)

        wait_gdb()
        log(f"esperando {args.startup_wait}s a que cargue el savestate")
        time.sleep(args.startup_wait)

        client = GdbClient()
        client.interrupt()
        client.insert_breakpoint(TARGET_BP)
        log("breakpoint armado en 0x8C024208, confirmando orden de equipo")
        client.cont()
        time.sleep(0.5)
        for button in args.order:
            send_pad(args.pad_player, "press", ORDER_BUTTONS[button])
            time.sleep(0.08)
        for button in args.order:
            send_pad(other_player, "press", ORDER_BUTTONS[button])
            time.sleep(0.08)

        log(f"orden confirmado ({args.order}), esperando hasta {args.settle:.0f}s "
            "por la transicion de carga - siguiendo TODOS los hits, no solo el primero")
        start = time.monotonic()
        hit_count = 0
        compressed_count = 0
        while time.monotonic() - start < args.settle:
            remaining = args.settle - (time.monotonic() - start)
            try:
                reply = client.wait_stop(timeout=min(10.0, max(remaining, 0.1)))
                pc = client.read_pc()
                if pc == TARGET_BP:
                    hit_count += 1
                    elapsed = time.monotonic() - start
                    regs = client.read_regs()
                    r4 = regs[4]
                    compressed = None
                    try:
                        inner_ptr = int.from_bytes(client.read_mem(r4 + 12, 4), "little")
                        flag_val = int.from_bytes(client.read_mem(inner_ptr + 28, 4), "little")
                        compressed = bool(flag_val & 0x80000000)
                    except Exception as e:
                        log(f"hit#{hit_count} @ {elapsed:.1f}s: no pude leer flag ({e})")
                    if compressed is not None:
                        log(f"hit#{hit_count} @ {elapsed:.1f}s: objeto={r4:#x} "
                            f"inner={inner_ptr:#x} flag@+28={flag_val:#x} "
                            f"comprimido={compressed}")
                        if compressed:
                            compressed_count += 1
                            log("    *** ESTE ES COMPRIMIDO - camino LZSS activo ahora ***")
                    hit = True
                    client.cont()
                else:
                    log(f"stop inesperado en PC={pc:#x}, sigo esperando")
                    client.cont()
            except socket.timeout:
                elapsed = time.monotonic() - start
                log(f"sin hit todavia ({elapsed:.0f}/{args.settle:.0f}s, "
                    f"{hit_count} hits hasta ahora, {compressed_count} comprimidos)")
                continue

        log(f"total: {hit_count} hits en 0x8C024208, {compressed_count} marcados comprimido")
        if not hit:
            log("no disparo ni una vez dentro de la ventana de espera")
        client.interrupt()

        client.remove_breakpoint(TARGET_BP)
        client.cont()
        client.close()
    finally:
        log("cerrando flycast-gdb y daemons")
        for p in procs:
            p.terminate()
        for p in procs:
            try:
                p.wait(timeout=5)
            except subprocess.TimeoutExpired:
                p.kill()

    log("=== resultado ===")
    if hit:
        log("0x8C024208 SI disparo durante la transicion de Order Select -> stage")
    else:
        log("0x8C024208 NUNCA disparo durante la confirmacion de orden + settle")
    return 0 if hit else 1


if __name__ == "__main__":
    raise SystemExit(main())
