#!/usr/bin/env python3
"""Prueba que boton lleva al super de Ralf (236236) en el recomp.

Para cada boton (lp/hp/lk/hk) hace el motion 236236 y anota la accion a la que
llega el luchador. El identificador de la accion es el que publica el
muestreo del versus.
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts/run_recomp_versus.py"
OUT = Path("/tmp/opencode/ralf-buttons")

QCF = [(["down"], 3), (["down", "right"], 3), (["right"], 2)]


def scenario(button: str, at: int = 70) -> str:
    lines = ["version = 1", "seed = 1", "duration_frames = 160",
             "boot_timeout_frames = 40000", "",
             "[p1]", 'team = ["ralf", "ash", "oswald"]', 'order = "ABC"',
             "leader = 1", "", "[p2]", 'team = ["oswald", "terry", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    t = at
    for buttons, frames in QCF:
        lines += ["[[actions]]", "player = 1", f"at = {t}", f"frames = {frames}",
                  "buttons = [" + ", ".join(f'"{b}"' for b in buttons) + "]", ""]
        t += frames
    for buttons, frames in QCF:
        lines += ["[[actions]]", "player = 1", f"at = {t}", f"frames = {frames}",
                  "buttons = [" + ", ".join(f'"{b}"' for b in buttons) + "]", ""]
        t += frames
    lines += ["[[actions]]", "player = 1", f"at = {t}", "frames = 3",
              f'buttons = ["{button}"]', ""]
    return "\n".join(lines)


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    for button in ("lp", "hp", "lk", "hk"):
        sc = OUT / f"ralf-{button}.toml"
        sc.write_text(scenario(button))
        out = OUT / f"ralf-{button}"
        if out.exists():
            shutil.rmtree(out)
        proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                               "--scenario", str(sc), "--out", str(out)],
                              cwd=ROOT, capture_output=True, text=True)
        if proc.returncode != 0:
            print(f"boton {button}: la corrida fallo")
            continue
        seen = []
        for line in (out / "events.ndjson").open():
            row = json.loads(line)
            if row.get("kind") != "sample":
                continue
            p1 = next((p for p in (row.get("players") or []) if p.get("player") == 1), None)
            if p1 and (not seen or seen[-1][1] != p1["actionID"]):
                seen.append((row.get("fight_frame"), p1["actionID"]))
        print(f"boton {button}: {seen}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
