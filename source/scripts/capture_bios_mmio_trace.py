#!/usr/bin/env python3
"""Captura la traza MMIO del arranque de la BIOS con flycast instrumentado.

Lanza un flycast-gdb propio con KOFXI_BIOS_MMIO_TRACE apuntando a un archivo,
en modo intérprete (el trace vive en los wrappers de memoria del intérprete,
ver tools/flycast/README.md), sin GDB ni savestate, y espera hasta que la
BIOS escribe su último registro (CCR = 0x00000808 en pc 0x94C, justo antes del
salto al juego). Después cierra solo el proceso que lanzó y normaliza la traza
con scripts/normalize_bios_mmio_trace.py.

Ejemplo (reproduce el fixture de decomp/bios/tests/fixtures/):
    python3 scripts/capture_bios_mmio_trace.py \\
        --raw /tmp/bios_mmio_raw.jsonl --out /tmp/bios_mmio_rle.jsonl
    python3 scripts/compare_bios_mmio_trace.py \\
        decomp/bios/tests/fixtures/kofxi_boot_mmio_rle.jsonl /tmp/bios_mmio_rle.jsonl

Salida: 0 si la captura terminó; 1 si hubo timeout o error.
"""

from __future__ import annotations

import argparse
import json
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
DEFAULT_FLYCAST = pathlib.Path.home() / "flycast-debugger" / "flycast-gdb"
DEFAULT_ROM = pathlib.Path.home() / "Documents" / "Flycast CDI" / "kofxi.zip"

# Último acceso del boot antes de `jmp` al juego (boot_launch_game, 0x94C).
FINAL_ADDR = "0xFF00001C"
FINAL_VALUE = "0x00000808"

CONFIG = ",".join((
    "config:Dynarec.Enabled=no",
    "config:Debug.GDBEnabled=no",
    "config:Dreamcast.AutoLoadState=no",
))
# El tipo de cable (PDTRA bits 9:8) sale de Dreamcast.Cable, que flycast toma
# de emu.cfg si no se fija: se fija siempre (la referencia usa 0).


def trace_lines(path: pathlib.Path) -> list[str]:
    if not path.exists():
        return []
    return path.read_text(encoding="utf-8", errors="replace").splitlines()


def trace_finished(path: pathlib.Path) -> bool:
    lines = trace_lines(path)
    if not lines:
        return False
    for line in reversed(lines[-5:]):
        try:
            record = json.loads(line)
        except json.JSONDecodeError:
            continue  # línea a medio escribir
        return (record.get("op") == "W" and record.get("addr") == FINAL_ADDR
                and record.get("value") == FINAL_VALUE)
    return False


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--flycast", type=pathlib.Path, default=DEFAULT_FLYCAST)
    parser.add_argument("--rom", type=pathlib.Path, default=DEFAULT_ROM)
    parser.add_argument("--raw", type=pathlib.Path, required=True,
                        help="traza cruda que escribe flycast")
    parser.add_argument("--out", type=pathlib.Path, required=True,
                        help="traza normalizada (formato del fixture)")
    parser.add_argument("--bios-zip", type=pathlib.Path,
                        help="awbios.zip propio (p. ej. una BIOS reconstruida). Se copia "
                             "al directorio de datos temporal, donde flycast lo busca "
                             "antes que en su ContentPath (ojo: flycast NO busca la BIOS "
                             "en la carpeta del juego, y la busca por CRC antes que por "
                             "nombre; una BIOS modificada solo se encuentra por el nombre "
                             "bios0.ic23 dentro de este zip)")
    parser.add_argument("--data-home", type=pathlib.Path,
                        help="XDG_DATA_HOME a usar y CONSERVAR (para encadenar arranques "
                             "con la SRAM/flash guardadas). Por defecto uno temporal que se borra")
    parser.add_argument("--cable", type=int, default=0, choices=range(4),
                        help="Dreamcast.Cable (PDTRA bits 9:8); la referencia usa 0")
    parser.add_argument("--env", action="append", default=[], metavar="VAR=VALOR",
                        help="variable de entorno extra para flycast (inyecciones de "
                             "KOFXI_AW_NO_RAMTEST_SKIP, KOFXI_FAULT_*; ver tools/flycast)")
    parser.add_argument("--stop", choices=("launch", "idle", "lines"), default="launch",
                        help="launch: hasta el salto al juego; idle: hasta que la traza deja "
                             "de crecer (halt de ERROR 00); lines: hasta --max-lines (bucle "
                             "infinito de ERROR 01)")
    parser.add_argument("--idle-secs", type=float, default=8.0)
    parser.add_argument("--max-lines", type=int, default=3000)
    parser.add_argument("--timeout", type=float, default=180.0)
    args = parser.parse_args()

    for path in (args.flycast, args.rom):
        if not path.exists():
            print(f"no existe: {path}", file=sys.stderr)
            return 1
    if args.raw.exists():
        args.raw.unlink()

    # Directorio de datos temporal: flycast guarda ahí la SRAM del cart
    # (<juego>.nvmem) y la flash de la BIOS (<juego>.nvmem2) al salir. El camino
    # NOTICE de la BIOS BORRA la SRAM, así que con el directorio real cada
    # captura pisaría los saves del usuario. Además deja la corrida determinista
    # (SRAM y flash de backup siempre en su estado inicial).
    keep_data_home = args.data_home is not None
    if keep_data_home:
        args.data_home.mkdir(parents=True, exist_ok=True)
        data_home = str(args.data_home.resolve())
    else:
        data_home = tempfile.mkdtemp(prefix="flycast_capture_")
    env = dict(os.environ, KOFXI_BIOS_MMIO_TRACE=str(args.raw),
               XDG_DATA_HOME=data_home)
    for item in args.env:
        name, _, value = item.partition("=")
        env[name] = value
    if args.bios_zip is not None:
        if not args.bios_zip.exists():
            print(f"no existe: {args.bios_zip}", file=sys.stderr)
            return 1
        for sub in ("flycast", "flycast/data"):
            dest = pathlib.Path(data_home) / sub
            dest.mkdir(parents=True, exist_ok=True)
            shutil.copy(args.bios_zip, dest / "awbios.zip")
    config = CONFIG + f",config:Dreamcast.Cable={args.cable}"
    command = [str(args.flycast), "-config", config, str(args.rom)]
    print("lanzando:", " ".join(command))
    child = subprocess.Popen(command, env=env, stdout=subprocess.DEVNULL,
                             stderr=subprocess.DEVNULL)
    try:
        deadline = time.monotonic() + args.timeout
        last_len, last_change = -1, time.monotonic()
        while time.monotonic() < deadline:
            if child.poll() is not None:
                print(f"flycast terminó antes de tiempo (código {child.returncode})",
                      file=sys.stderr)
                return 1
            if args.stop == "launch" and trace_finished(args.raw):
                break
            n = len(trace_lines(args.raw))
            if args.stop == "lines" and n >= args.max_lines:
                break
            if n != last_len:
                last_len, last_change = n, time.monotonic()
            elif args.stop == "idle" and n > 0 and time.monotonic() - last_change >= args.idle_secs:
                break
            time.sleep(0.5)
        else:
            print(f"timeout: la BIOS no llegó al salto al juego en {args.timeout}s",
                  file=sys.stderr)
            return 1
    finally:
        if child.poll() is None:
            child.terminate()
            try:
                child.wait(timeout=10)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait()

    if not keep_data_home:
        shutil.rmtree(data_home, ignore_errors=True)
    return subprocess.call([sys.executable,
                            str(ROOT / "scripts" / "normalize_bios_mmio_trace.py"),
                            str(args.raw), str(args.out)])


if __name__ == "__main__":
    raise SystemExit(main())
