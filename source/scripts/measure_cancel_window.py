#!/usr/bin/env python3
"""Mide la ventana de cancelacion de un normal en el recomp.

Un normal se cancela a super/especial si la entrada llega mientras el motor
permite la transicion. Aqui se hace un golpe controlado y se prueba la entrada
del super con varios retardos: si la accion del atacante cambia a la del super,
el cancel salio.

El resultado son observaciones del recomp (no del original) y sirve para
contrastar con los datos estaticos del UNI.

Uso:
    python3 scripts/measure_cancel_window.py --character kula --normal 99 --delays 0,4,8,12,16,20
"""
from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts/run_recomp_versus.py"

# 236236+A: dos circulos hacia delante con A al final.
QCF = [(["down"], 3), (["down", "right"], 3), (["right"], 2)]
SUPER = QCF + QCF + [(["a"], 3)]


def scenario_text(character: str, normal_button: str, delay: int, duration: int,
                  normal_at: int = 75, defender: str = "oswald",
                  hold_clock: bool = False) -> str:
    # El arranque de K' tarda mas que el de los demas (su entrada espera a que
    # el reloj de ronda se agote), asi que el timeout de arranque se sube.
    lines = [f"version = 1", "seed = 1", f"duration_frames = {duration}",
             "boot_timeout_frames = 120000", "",
             f"# Cancelacion de la accion normal: el super se introduce {delay} frames",
             "# despues del golpe.",
             "[p1]", f'team = ["{character}", "ash", "oswald"]', 'order = "ABC"',
             "leader = 1", "", "[p2]", f'team = ["{defender}", "terry", "ryo"]',
             'order = "ABC"', "leader = 1", "",
             "[[resource_controls]]", "player = 1", "at = 5", "first = 336",
             "second = 336", ""]
    lines += ["[[actions]]", "player = 1", f"at = {normal_at}", "frames = 4",
              'buttons = ["down", "%s"]' % normal_button, ""]
    at = normal_at + delay
    for buttons, frames in SUPER:
        lines += ["[[actions]]", "player = 1", f"at = {at}", f"frames = {frames}",
                  "buttons = [" + ", ".join(f'"{b}"' for b in buttons) + "]", ""]
        at += frames
    if hold_clock:
        # El reloj de ronda tiene 99 segundos y la entrada de K' tarda mas que
        # eso.  El modo `rearm` lo deja correr hasta 0 y lo repone: hace falta
        # asi porque el script de entrada de K' (opcode A075) compara el reloj
        # con 0 y solo encola el estado siguiente cuando se agota.
        lines += ["[[clock]]", "at = 0", "value = 99", "hold = 1", "boot_at = 5400",
                  "rearm = 1", "",
                  "[[flags]]", "at = 0", "clear = 0x40000", ""]
    return "\n".join(lines)


def run(scenario: Path, out: Path) -> dict:
    if out.exists():
        shutil.rmtree(out)
    proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                           "--scenario", str(scenario), "--out", str(out)],
                          cwd=ROOT, capture_output=True, text=True)
    if proc.returncode != 0:
        raise SystemExit(f"la corrida fallo:\n{proc.stdout}\n{proc.stderr}")
    actions = []
    for line in (out / "events.ndjson").open():
        row = json.loads(line)
        if row.get("kind") != "sample":
            continue
        p1 = next((p for p in (row.get("players") or []) if p.get("player") == 1), None)
        if p1:
            actions.append((row["frame"], p1["actionID"]))
    return {"actions": actions}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--character", required=True)
    parser.add_argument("--normal", type=int, required=True, help="accion del normal")
    parser.add_argument("--button", required=True, help="boton del normal (lp/hp/lk/hk)")
    parser.add_argument("--delays", default="0,4,8,12,16,20")
    parser.add_argument("--duration", type=int, default=260)
    parser.add_argument("--defender", default="oswald")
    parser.add_argument("--normal-at", type=int, default=75,
                        help="frame de pelea en el que se hace el normal")
    parser.add_argument("--out-root", type=Path, default=ROOT / "artifacts/versus")
    parser.add_argument("--hold-clock", action="store_true",
                        help="sostiene el reloj de ronda y limpia el flag de fin por tiempo")
    args = parser.parse_args()
    results = {}
    for delay in [int(d) for d in args.delays.split(",")]:
        with_label = f"cancel-{args.character}-a{args.normal}-d{delay}"
        out = args.out_root / with_label
        scenario = out.with_suffix(".toml")
        scenario.parent.mkdir(parents=True, exist_ok=True)
        scenario.write_text(scenario_text(args.character, args.button, delay, args.duration,
                                         args.normal_at, args.defender, args.hold_clock))
        info = run(scenario, out)
        seen = []
        for frame, action in info["actions"]:
            if not seen or seen[-1][1] != action:
                seen.append((frame, action))
        cancelled = any(action != args.normal and action not in (0, 1, 2, 4, 5, 6, 87)
                        for _, action in seen)
        results[delay] = {"cancelled": cancelled, "actions": seen}
        print(f"retardo {delay:3}: cancelo={cancelled}  {seen}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
