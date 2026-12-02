#!/usr/bin/env python3
"""Comprueba que el versus del recomp arranca una pelea para cada personaje.

En el versus, la pelea empieza con el reloj de ronda a 99 y sin el flag de
fin por tiempo.  Con K' el flag ya está puesto y el reloj a 0, así que la
ronda se cierra en el frame ~123 y no hay combate (esto bloquea el estudio
del dash de K' en headless).

El script lanza un versus corto por personaje y publica el estado inicial:
`timeover`, `clock`, la primera escena y las acciones de los dos jugadores.

Uso:
    python3 scripts/check_versus_start.py ash kyo k-prime kula
    python3 scripts/check_versus_start.py --all
"""
from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts/run_recomp_versus.py"

SCENARIO = """version = 1
seed = 1
duration_frames = {duration}
boot_timeout_frames = 40000

[p1]
team = ["{character}", "{filler_a}", "{filler_b}"]
order = "ABC"
leader = 1

[p2]
team = ["{opponent_a}", "{opponent_b}", "{opponent_c}"]
order = "ABC"
leader = 1
"""

ROSTER = ("ash oswald shen-woo elisabeth duo-lon benimaru terry kim duck-king ryo "
          "yuri king b-jenet gato tizoc ralf clark whip athena kensou momoko vanessa "
          "blue-mary ramon malin kasumi eiji k-prime kula maxima kyo iori shingo gai "
          "hayate adelheid silber jyazu shion magaki").split()


def teams_for(character: str) -> tuple[list[str], list[str]]:
    """Equipos sin repetir personaje: el que se prueba y tres rivales."""
    pool = [name for name in ROSTER if name != character]
    return [character] + pool[:2], pool[2:5]


def check(character: str, out_root: Path, duration: int) -> dict:
    with tempfile.TemporaryDirectory() as tmp:
        scenario = Path(tmp) / "s.toml"
        mine, theirs = teams_for(character)
        scenario.write_text(SCENARIO.format(
            character=character, duration=duration,
            filler_a=mine[1], filler_b=mine[2],
            opponent_a=theirs[0], opponent_b=theirs[1], opponent_c=theirs[2]))
        out = out_root / f"versus-start-{character}"
        if out.exists():
            shutil.rmtree(out)
        proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                               "--scenario", str(scenario), "--out", str(out)],
                              cwd=ROOT, capture_output=True, text=True)
        events = out / "events.ndjson"
        if proc.returncode != 0 or not events.exists():
            return {"character": character, "status": "no-run",
                    "error": (proc.stdout + proc.stderr)[-300:]}
        first = None
        scenes = []
        for line in events.open():
            row = json.loads(line)
            if row.get("kind") != "sample":
                continue
            if first is None:
                first = row
            if not scenes or scenes[-1] != row.get("scene"):
                scenes.append(row.get("scene"))
        return {
            "character": character,
            "status": "ok",
            "timeover": first.get("timeover"),
            "clock": first.get("clock"),
            "scenes": scenes,
            "actions": [p.get("actionID") for p in first.get("players") or []],
        }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("characters", nargs="*")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--duration", type=int, default=120)
    parser.add_argument("--out-root", type=Path, default=ROOT / "artifacts/versus")
    args = parser.parse_args()
    characters = list(ROSTER) if args.all else args.characters
    if not characters:
        parser.error("indica al menos un personaje (o --all)")
    broken = []
    for character in characters:
        result = check(character, args.out_root, args.duration)
        print(json.dumps(result))
        if result["status"] != "ok" or result.get("timeover") or not result.get("clock"):
            broken.append(character)
    if broken:
        print("personajes sin pelea inicial:", broken)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
