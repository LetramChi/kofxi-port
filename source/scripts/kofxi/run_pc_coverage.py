#!/usr/bin/env python3
"""Run flycast-gdb with the PC coverage trace and dump a bitmap.

The patched interpreter (tools/flycast/kofxi-debug.patch) sets one bit per
executed 2-byte slot of SDRAM when KOFXI_PC_TRACE=<file> is set. The bitmap is
written on SIGUSR1 and at clean exit. Use analyze_pc_coverage.py on the output.

Cold boot by default; --slot loads that savestate instead. Optional --cpu-select
sets the retail debug "Cpu Select" bit (CPU-vs-CPU) through GDB after settling.
Saves are isolated in a temp XDG_DATA_HOME so the real SRAM is never touched.
"""
from __future__ import annotations

import argparse
import os
import pathlib
import shutil
import signal
import subprocess
import sys
import random
import tempfile
import threading
import time

ROOT = pathlib.Path(__file__).resolve().parents[2]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
REAL_DATA = pathlib.Path.home() / ".local/share/flycast"
FLAGS = 0x8C35AB38
CPU_SELECT_BIT = 0x00080000
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(DEBUGGER))


def drive(stop: threading.Event, seed: int, player: str = "P1") -> None:
    """Coin + start + confirmaciones, y golpes aleatorios para las peleas."""
    from pad_seq import PadSeq
    rng = random.Random(seed)
    pad = PadSeq(player)

    def tap(btn, hold=0.08):
        pad.send(f"{btn}:1")
        stop.wait(hold)
        pad.send(f"{btn}:0")

    stop.wait(2.0)
    while not stop.is_set():
        for _ in range(2):
            tap("BTN_SELECT")
            stop.wait(0.3)
            tap("BTN_START")
            stop.wait(0.6)
        for _ in range(12):
            if rng.random() < 0.5:
                pad.send(f"HAT:{rng.choice(['LEFT', 'RIGHT', 'UP', 'DOWN'])}")
                stop.wait(0.2)
                pad.send("HAT:NEUTRAL")
            tap(rng.choice(["BTN_NORTH", "BTN_EAST", "BTN_SOUTH", "BTN_WEST",
                            "BTN_TL", "BTN_TR", "BTN_START"]))
            stop.wait(rng.uniform(0.3, 1.2))
    pad.close()


ATTACKS = ["BTN_NORTH", "BTN_EAST", "BTN_SOUTH", "BTN_WEST"]
ROLE_SECONDS = 25.0


def drive_vs(stop: threading.Event, seed: int, player: str) -> None:
    """Pelea 1P vs 2P: P1 empieza a la izquierda (avanza con RIGHT), P2 a la
    derecha (avanza con LEFT). Cada ROLE_SECONDS uno es atacante (avanza y
    encadena golpes/especiales) y el otro pasivo (bloquea agachado), y se
    alternan, para que ambos lados pierdan personajes. Cada ~20 s una ráfaga
    de menú (coin, 2 x start = sin pausa neta, A) para pasar continue,
    selección y pantallas de resultado."""
    from pad_seq import PadSeq
    rng = random.Random(seed)
    pad = PadSeq(player)
    fwd, back = ("RIGHT", "LEFT") if player == "P1" else ("LEFT", "RIGHT")
    t0 = time.monotonic()
    last_menu = t0

    def tap(btn, hold=0.06):
        pad.send(f"{btn}:1")
        stop.wait(hold)
        pad.send(f"{btn}:0")

    def hat(name, hold):
        pad.send(f"HAT:{name}")
        stop.wait(hold)

    def menu_burst():
        pad.send("HAT:NEUTRAL")
        for _ in range(2):
            tap("BTN_SELECT")
            stop.wait(0.3)
            tap("BTN_START")
            stop.wait(0.6)
        tap("BTN_NORTH")
        stop.wait(0.5)

    stop.wait(2.0)
    while not stop.is_set():
        now = time.monotonic()
        if now - last_menu > 20:
            menu_burst()
            last_menu = time.monotonic()
            continue
        # P1 ataca en los tramos pares, P2 en los impares
        slot = int((now - t0) // ROLE_SECONDS) % 2
        aggressor = (slot == 0) == (player == "P1")
        if aggressor:
            r = rng.random()
            if r < 0.30:                       # acercarse
                hat(fwd, rng.uniform(0.3, 0.8))
            elif r < 0.55:                     # media luna + botón
                hat("DOWN", 0.05)
                hat("DOWN" + fwd, 0.05)
                hat(fwd, 0.05)
                tap(rng.choice(ATTACKS))
            elif r < 0.70:                     # salto hacia delante y golpe
                hat("UP" + fwd, 0.15)
                hat("NEUTRAL", 0.05)
                tap(rng.choice(ATTACKS))
                stop.wait(0.4)
            else:                              # cadena de golpes cerca
                for _ in range(rng.randint(2, 5)):
                    tap(rng.choice(ATTACKS))
                    stop.wait(rng.uniform(0.08, 0.25))
            pad.send("HAT:NEUTRAL")
            stop.wait(0.05)
        else:
            hat("DOWN" + back, rng.uniform(0.8, 1.6))   # agachado bloqueando
            hat("NEUTRAL", 0.1)
    pad.close()


def manual_loop(fly, args) -> None:
    """Vuelca el bitmap cada args.snapshot s hasta que flycast termine."""
    curve = args.out.with_suffix(".curve.txt")
    t0 = time.monotonic()
    print("Juega. Al terminar cierra flycast (o Ctrl+C aquí); "
          f"snapshots cada {args.snapshot:g} s.")
    try:
        while fly.poll() is None:
            time.sleep(args.snapshot)
            if fly.poll() is not None:
                break
            fly.send_signal(signal.SIGUSR1)
            time.sleep(2)
            n = sum(bin(b).count("1") for b in args.out.read_bytes())
            with curve.open("a") as f:
                f.write(f"{time.monotonic() - t0:.0f}s\t{n} slots ejecutados\n")
    except KeyboardInterrupt:
        fly.send_signal(signal.SIGUSR1)
        time.sleep(3)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=pathlib.Path, required=True)
    ap.add_argument("--duration", type=float, default=120.0)
    ap.add_argument("--slot", type=int)
    ap.add_argument("--cpu-select", action="store_true")
    ap.add_argument("--pad-drive", action="store_true",
                    help="levanta el pad virtual P1 y juega arcade con inputs aleatorios")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--vs", action="store_true",
                    help="como --pad-drive pero con pads virtuales P1 y P2 (1P vs 2P)")
    ap.add_argument("--manual", action="store_true",
                    help="juegas tú: corre hasta que cierres flycast, con volcado "
                         "cada --snapshot s y una curva en <out>.curve.txt")
    ap.add_argument("--snapshot", type=float, default=30.0)
    ap.add_argument("--gdb-port", type=int, default=3410)
    ap.add_argument("--settle", type=float, default=8.0)
    args = ap.parse_args()

    xdg = pathlib.Path(tempfile.mkdtemp(prefix="kofxi_cov_xdg_"))
    (xdg / "flycast").mkdir()
    for name in ("dc_nvmem.bin", "kofxi.zip.nvmem"):
        if (REAL_DATA / name).exists():
            shutil.copy(REAL_DATA / name, xdg / "flycast" / name)
    if args.slot is not None:
        shutil.copy(REAL_DATA / f"kofxi_{args.slot}.state", xdg / "flycast")
    cfg = ["config:Dynarec.Enabled=no",
           f"config:Debug.GDBEnabled={'yes' if args.cpu_select else 'no'}",
           "config:Debug.GDBWaitForConnection=no",
           f"config:Debug.GDBPort={args.gdb_port}",
           f"config:Dreamcast.AutoLoadState={'yes' if args.slot is not None else 'no'}"]
    if args.slot is not None:
        cfg.append(f"config:Dreamcast.SavestateSlot={args.slot}")
    env = os.environ.copy()
    env.update(XDG_DATA_HOME=str(xdg), KOFXI_PC_TRACE=str(args.out))
    stop = threading.Event()
    players = ["P1", "P2"] if args.vs else ["P1"]
    daemons = []
    if args.pad_drive or args.vs:
        for pl in players:
            daemons.append(subprocess.Popen(
                [sys.executable, str(DEBUGGER / "virtual_pad_daemon.py"), pl],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                start_new_session=True))
        time.sleep(2)
    fly = subprocess.Popen([str(DEBUGGER / "flycast-gdb"), "-config",
                            ",".join(cfg), str(ROM)], cwd=DEBUGGER, env=env,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                           start_new_session=True)
    try:
        if args.pad_drive or args.vs:
            for i, pl in enumerate(players):
                fn = drive_vs if args.vs else drive
                threading.Thread(target=fn, args=(stop, args.seed + i, pl),
                                 daemon=True).start()
        time.sleep(args.settle)
        if args.cpu_select:
            from gdb_client import GdbClient
            c = GdbClient(port=args.gdb_port)
            c.interrupt()
            v = int.from_bytes(c.read_mem(FLAGS, 4), "little") | CPU_SELECT_BIT
            c.write_mem(FLAGS, v.to_bytes(4, "little"))
            c.cont()
        if args.manual:
            manual_loop(fly, args)
        else:
            time.sleep(max(0, args.duration - args.settle))
            fly.send_signal(signal.SIGUSR1)
            time.sleep(3)
    finally:
        stop.set()
        for d in daemons:
            d.terminate()
        fly.terminate()
        try:
            fly.wait(10)
        except subprocess.TimeoutExpired:
            fly.kill()
        shutil.rmtree(xdg, ignore_errors=True)
    ok = args.out.exists()
    print(f"{args.out}: {args.out.stat().st_size if ok else 'NO SE GENERÓ'}")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
