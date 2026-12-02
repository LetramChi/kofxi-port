#!/usr/bin/env python3
"""Arranca KOF XI desde reset (sin savestate) y deja correr el
intro/attract/demo N segundos sin ningun input, capturando el log de
AWCartridge (ya corregido - ver docs/research/rom/pk-lz-pal.md, seccion
"Correccion de la instrumentacion...") para ver que transiciones y cargas
de recursos ocurren naturalmente, sin asumir ningun camino de navegacion
particular. Al terminar corre scripts/correlate_dma_lz.py automaticamente.

A diferencia de scripts/capture_next_stage_lz.py, este script no manda
ningun input (no hace falta pad ni daemons) - solo observa lo que el juego
hace solo.

Uso:
    python3 scripts/capture_boot_demo_lz.py                 # 360s (6 min)
    python3 scripts/capture_boot_demo_lz.py --duration 180
"""
from __future__ import annotations

import argparse
import pathlib
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
MANIFEST = ROOT / "fs_extracted" / "_manifest.txt"
CORRELATE = ROOT / "scripts" / "correlate_dma_lz.py"


def log(msg: str) -> None:
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                  formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--duration", type=float, default=360.0,
                    help="segundos a dejar correr desde reset (default: 360 = 6 min)")
    ap.add_argument("--log", type=pathlib.Path, default=None,
                    help="ruta del log (default: /tmp/boot_demo_lz_capture_<timestamp>.log)")
    args = ap.parse_args()

    log_path = args.log or pathlib.Path(
        f"/tmp/boot_demo_lz_capture_{time.strftime('%Y%m%d_%H%M%S')}.log")

    fly_bin = DEBUGGER / "flycast-gdb"
    fly_cmd = [str(fly_bin), "-config",
               "config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,"
               "config:Dreamcast.AutoLoadState=no",
               str(ROM)]

    log_file = log_path.open("wb")
    log(f"lanzando flycast-gdb desde reset (sin savestate), log -> {log_path}")
    fly_proc = subprocess.Popen(fly_cmd, cwd=DEBUGGER, start_new_session=True,
                                 stdout=log_file, stderr=subprocess.STDOUT)
    try:
        log(f"dejando correr {args.duration:.0f}s sin ningun input "
            "(boot -> intro -> attract/demo)")
        time.sleep(args.duration)
    finally:
        log("cerrando flycast-gdb")
        fly_proc.terminate()
        try:
            fly_proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            fly_proc.kill()
        log_file.close()

    log(f"corriendo correlate_dma_lz.py sobre {log_path}")
    result = subprocess.run(
        [sys.executable, str(CORRELATE), str(log_path), str(MANIFEST)],
        capture_output=True, text=True)

    lines = result.stdout.splitlines()
    lz_hits = [line for line in lines if " LZ " in line]
    unmapped = sum(1 for line in lines if "UNMAPPED" in line)
    other = len(lines) - len(lz_hits) - unmapped
    log(f"correlate_dma_lz.py: {len(lines)} lineas ({len(lz_hits)} LZ, "
        f"{other} other, {unmapped} UNMAPPED)")

    if lz_hits:
        log(f"{len(lz_hits)} ventana(s) DMA cayeron dentro de un .lz conocido:")
        for line in lz_hits:
            print(f"  {line}")
    else:
        log("sin hits .lz en esta ventana")

    for marker in ("KOFXI_NEXT_STAGE_DMA", "KOFXI_NEXT_STAGE_MPR", "KOFXI_LZ0614"):
        count = sum(1 for l in log_path.read_text(errors="replace").splitlines()
                     if marker in l)
        log(f"{marker}: {count} hit(s)")

    return 0 if lz_hits else 1


if __name__ == "__main__":
    raise SystemExit(main())
