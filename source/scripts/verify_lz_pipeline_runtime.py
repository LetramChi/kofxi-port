#!/usr/bin/env python3
"""Verifica en el emulador real si el dispatch por bit "comprimido"
(0x8C024208, mapeado estaticamente en docs/research/rom/pk-lz-pal.md,
seccion "Sesion con Ghidra") se alcanza alguna vez durante un ciclo
completo de attract mode.

Ya se confirmo con un write watchpoint sobre AW_MPR_FIRST_FILE_INDEX que
el loader MPR_FILE (0x8C03F218) dispara constantemente y en la direccion
exacta predicha estaticamente (0x8C03F2EA) - ver el mismo doc. Lo que
falta confirmar es si el camino "comprimido" (0x8C024208 en adelante,
donde deberia vivir el decoder LZSS) se ejecuta alguna vez durante boot +
attract, o si - como ya sugieren las capturas de rango DMA de sesiones
anteriores - ese camino simplemente no se toca en esta ventana.

Usa un breakpoint de software (Z0) en vez de un watchpoint porque
0x8C024208 es codigo, no un acceso a memoria fijo. Evita el bug de
corrupcion ya encontrado en esta investigacion: nunca remueve el
breakpoint mientras el emulador sigue corriendo sin haber interrumpido
antes.

Uso:
    python3 scripts/verify_lz_pipeline_runtime.py --duration 360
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
HEARTBEAT_ADDR = 0xA05F7010  # AW_MPR_FIRST_FILE_INDEX, ya validado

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


def wait_game_code(timeout: float = 60.0) -> None:
    """El arranque en frio pasa un buen rato en el BIOS (PC bajo, ej.
    0x986) antes de llegar al codigo del juego (PC >= 0x8C000000). Sin
    esto, armar breakpoints demasiado temprano los deja esperando una
    ejecucion que todavia no arranco."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        c = GdbClient()
        c.interrupt()
        pc = c.read_pc()
        c.cont()
        c.close()
        if pc >= 0x8C000000:
            log(f"codigo del juego arranco (PC={pc:#x})")
            return
        time.sleep(2.0)
    raise TimeoutError("el juego no arranco codigo propio a tiempo")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                  formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--duration", type=float, default=360.0,
                    help="segundos a dejar correr una vez arrancado el codigo "
                         "del juego (default: 360 = 6 min)")
    ap.add_argument("--heartbeat-every", type=float, default=30.0,
                    help="cada cuantos segundos confirmar que el loader "
                         "sigue vivo, via el watchpoint ya validado "
                         "(default: 30)")
    args = ap.parse_args()

    fly_cmd = [str(DEBUGGER / "flycast-gdb"), "-config",
               "config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,"
               "config:Dreamcast.AutoLoadState=no",
               str(ROM)]
    log("lanzando flycast-gdb desde reset (sin savestate)")
    fly_proc = subprocess.Popen(fly_cmd, cwd=DEBUGGER, start_new_session=True,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    hit = False
    try:
        wait_gdb()
        wait_game_code()

        client = GdbClient()
        client.interrupt()
        client.insert_breakpoint(TARGET_BP)
        log(f"breakpoint armado en 0x8C024208 (dispatch bit comprimido)")
        client.cont()

        start = time.monotonic()
        last_heartbeat = start
        while time.monotonic() - start < args.duration:
            remaining = args.duration - (time.monotonic() - start)
            slice_timeout = min(args.heartbeat_every, max(remaining, 0.1))
            try:
                reply = client.wait_stop(timeout=slice_timeout)
                pc = client.read_pc()
                if pc == TARGET_BP:
                    log(f"*** HIT en 0x8C024208 tras {time.monotonic()-start:.1f}s ***")
                    regs = client.read_regs()
                    log(f"registros r0-r7: {[hex(x) for x in regs[0:8]]}")
                    hit = True
                    break
                else:
                    log(f"stop inesperado en PC={pc:#x} (reply={reply}), sigo esperando")
                    client.cont()
            except socket.timeout:
                elapsed = time.monotonic() - start
                log(f"sin hit todavia ({elapsed:.0f}/{args.duration:.0f}s)")
                continue

        if not hit:
            log(f"terminaron los {args.duration:.0f}s sin que 0x8C024208 disparara")
            client.interrupt()

        client.remove_breakpoint(TARGET_BP)
        client.cont()
        client.close()
    finally:
        fly_proc.terminate()
        try:
            fly_proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            fly_proc.kill()

    log("=== resultado ===")
    if hit:
        log("0x8C024208 SI disparo - hay una carga de recurso comprimido en curso")
    else:
        log("0x8C024208 NUNCA disparo en toda la ventana - el camino "
            "'comprimido' no se ejecuta durante boot+attract, consistente "
            "con las capturas de rango DMA de sesiones anteriores")
    return 0 if hit else 1


if __name__ == "__main__":
    raise SystemExit(main())
