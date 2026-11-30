#!/usr/bin/env python3
"""Captura automatica de la ventana DMA de next_stage.lz (bloqueo documentado
en docs/research/rom/pk-lz-pal.md, seccion "Bloqueo actual").

Reusa el hallazgo de scripts/leader_select_probe.py: SavestateSlot=1 deja el
juego parado en Order Select, y confirmar el orden de equipo (A/B/C en ambos
lados) dispara la transicion de carga de stage - el mismo punto donde
next_stage.lz deberia pedirse via AWCartridge::GetDmaPtr(). El binario ya
tiene la instrumentacion ad-hoc (KOFXI_MPR_FILE/KOFXI_NEXT_STAGE_DMA/
KOFXI_LZ_HEADER, agregada en el commit "avances con el lz") emitiendo a
stderr - este script solo la redirige a un log con nombre fijo y corre
scripts/correlate_dma_lz.py sobre el resultado automaticamente, en vez de
hacerlo a mano cada vez.

Uso:
    python3 scripts/capture_next_stage_lz.py
    python3 scripts/capture_next_stage_lz.py --order ACB --settle 20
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
MANIFEST = ROOT / "fs_extracted" / "_manifest.txt"
CORRELATE = ROOT / "scripts" / "correlate_dma_lz.py"
GDB_PORT = 3263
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
                    help="SavestateSlot con el juego en Order Select (default: 1)")
    ap.add_argument("--order", default="ABC",
                    choices=tuple("".join(p) for p in
                                  __import__("itertools").permutations("ABC")),
                    help="orden de equipo a confirmar en ambos lados (default: ABC)")
    ap.add_argument("--pad-player", default="P1", choices=("P1", "P2"),
                    help="daemon fisico que confirma primero (default: P1)")
    ap.add_argument("--startup-wait", type=float, default=5.0,
                    help="segundos tras abrir GDB para que cargue el state")
    ap.add_argument("--settle", type=float, default=15.0,
                    help="segundos a dejar correr despues de confirmar el "
                         "orden, para que la transicion de stage termine "
                         "de cargar (default: 15)")
    ap.add_argument("--log", type=pathlib.Path, default=None,
                    help="ruta del log de stderr (default: "
                         "/tmp/next_stage_lz_capture_<timestamp>.log)")
    args = ap.parse_args()

    other_player = "P2" if args.pad_player == "P1" else "P1"
    log_path = args.log or pathlib.Path(
        f"/tmp/next_stage_lz_capture_{time.strftime('%Y%m%d_%H%M%S')}.log")

    procs: list[subprocess.Popen] = []
    log_file = log_path.open("wb")
    try:
        for player in ("P1", "P2"):
            procs.append(subprocess.Popen(
                [sys.executable, "virtual_pad_daemon.py", player],
                cwd=DEBUGGER, start_new_session=True))
        procs.append(subprocess.Popen(
            [sys.executable, "reporter_service.py"],
            cwd=DEBUGGER, start_new_session=True))

        fly_bin = DEBUGGER / "flycast-gdb"
        fly_cmd = [str(fly_bin), "-config",
                   "config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,"
                   f"config:Dreamcast.AutoLoadState=yes,config:Dreamcast.SavestateSlot={args.slot}",
                   str(ROM)]
        log(f"lanzando flycast-gdb (slot={args.slot}), log -> {log_path}")
        fly_proc = subprocess.Popen(fly_cmd, cwd=DEBUGGER, start_new_session=True,
                                     stdout=log_file, stderr=subprocess.STDOUT)
        procs.append(fly_proc)

        wait_gdb()
        log(f"esperando {args.startup_wait}s a que cargue el savestate")
        time.sleep(args.startup_wait)

        client = GdbClient()
        client.interrupt()
        log("PAUSADO en Order Select, confirmando orden de equipo")
        client.cont()
        time.sleep(0.5)
        for button in args.order:
            send_pad(args.pad_player, "press", ORDER_BUTTONS[button])
            time.sleep(0.08)
        for button in args.order:
            send_pad(other_player, "press", ORDER_BUTTONS[button])
            time.sleep(0.08)
        client.close()

        log(f"orden confirmado ({args.order}), dejando correr {args.settle}s "
            f"para que la transicion de stage cargue next_stage.lz")
        time.sleep(args.settle)
    finally:
        log("cerrando flycast-gdb y daemons")
        for p in procs:
            p.terminate()
        for p in procs:
            try:
                p.wait(timeout=5)
            except subprocess.TimeoutExpired:
                p.kill()
        log_file.close()

    log(f"corriendo correlate_dma_lz.py sobre {log_path}")
    result = subprocess.run(
        [sys.executable, str(CORRELATE), str(log_path), str(MANIFEST)],
        capture_output=True, text=True)
    print(result.stdout, end="")
    if result.stderr:
        print(result.stderr, end="", file=sys.stderr)

    lz_hits = [line for line in result.stdout.splitlines() if " LZ " in line]
    if lz_hits:
        log(f"{len(lz_hits)} ventana(s) DMA cayeron dentro de un .lz conocido:")
        for line in lz_hits:
            print(f"  {line}")
        return 0
    else:
        log("sin hits .lz en esta ventana - revisa el log crudo en "
            f"{log_path} (buscar KOFXI_NEXT_STAGE_DMA/KOFXI_LZ_HEADER) "
            "por si la transicion no llego a dispararse o next_stage.lz "
            "carga por una ruta que este log todavia no cubre")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
