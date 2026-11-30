#!/usr/bin/env python3
"""Mide en headless los contadores de un golpe de Ash contra un rival.

Corre las corridas de *impacto* y *bloqueo* de un mismo escenario (misma
distancia, misma entrada) y lee de las muestras del versus los contadores del
defensor: vida, stun y guardia. Es la medida que usa la matriz de frame data
(`docs/research/runtime/ash-frame-data.json`): el dano es la caida de la vida,
el hitstun la del stun y el blockstun la de la guardia.

Los golpes llevan una tirada aleatoria de +-4 % en el dano (el termino
`random_term` de la formula del motor), asi que un solo golpe no discrimina
el valor exacto.

Uso:
    python3 scripts/measure_ash_normal.py --button a --approach 44
    python3 scripts/measure_ash_normal.py --button x --approach 44 --block-at 74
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

TEMPLATE = """version = 1
seed = {seed}
duration_frames = {duration}
boot_timeout_frames = 12000

# Golpe controlado de Ash: aproximacion y pulsacion; el rival {defender}.
# {comment}
[p1]
team = ["ash", "oswald", "shen-woo"]
order = "ABC"
leader = 1

[p2]
team = ["{defender}", "terry", "ryo"]
order = "ABC"
leader = 1

[[actions]]
player = 1
at = 10
frames = {approach}
buttons = ["right"]

[[actions]]
player = 1
at = 75
frames = 8
buttons = ["{button}"]
{extra}"""


def sample_counters(events: Path, defender_char: int) -> dict:
    """Contadores del defensor y la accion de Ash en la ventana del golpe.

    Los contadores se recuperan solos (el stun y la guardia vuelven a su
    valor), asi que la medida es el minimo observado, no el ultimo.
    """
    first = None
    minimum = None
    action = None
    for line in events.open():
        row = json.loads(line)
        if row.get("kind") != "sample":
            continue
        players = row.get("players") or []
        p1 = next((p for p in players if p.get("char_id") == 0), None)
        p2 = next((p for p in players if p.get("char_id") == defender_char), None)
        if not p1 or not p2:
            continue
        if first is None:
            first = p2
        if minimum is None:
            minimum = dict(p2)
        else:
            for key in ("health", "stun", "guard"):
                minimum[key] = min(minimum[key], p2[key])
        if action is None and p1["actionID"] not in (0, 1, 2, 4, 5, 6, 87):
            action = p1["actionID"]
    if first is None:
        raise SystemExit("sin muestras del defensor")
    return {
        "ash_action": action,
        "health": [first["health"], minimum["health"]],
        "stun": [first["stun"], minimum["stun"]],
        "guard": [first["guard"], minimum["guard"]],
    }


def run(scenario: Path, out: Path) -> None:
    if out.exists():
        shutil.rmtree(out)
    proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                           "--scenario", str(scenario), "--out", str(out)],
                          cwd=ROOT, capture_output=True, text=True)
    if proc.returncode != 0:
        raise SystemExit(f"la corrida fallo:\n{proc.stdout}\n{proc.stderr}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--button", required=True, help="boton del escenario (lp/hp/lk/hk)")
    parser.add_argument("--approach", type=int, default=44)
    parser.add_argument("--defender", default="kim")
    parser.add_argument("--defender-char", type=int, default=7)
    parser.add_argument("--block-at", type=int, default=74)
    parser.add_argument("--duration", type=int, default=300)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--out-root", type=Path, default=ROOT / "artifacts/versus")
    parser.add_argument("--label", default=None)
    args = parser.parse_args()
    label = args.label or f"fd-ash-{args.button}-a{args.approach}-{args.defender}"
    block = (f'\n[[actions]]\nplayer = 2\nat = {args.block_at}\nframes = 28\n'
             f'buttons = ["right"]\n')
    results = {}
    with tempfile.TemporaryDirectory() as tmp:
        for trial, extra, comment in (
                ("hit", "", "El rival queda neutral."),
                ("block", block, "El rival mantiene atras para bloquear.")):
            scenario = Path(tmp) / f"{trial}.toml"
            scenario.write_text(TEMPLATE.format(
                seed=args.seed, duration=args.duration, approach=args.approach,
                button=args.button, defender=args.defender, extra=extra,
                comment=comment))
            out = args.out_root / f"{label}-{trial}"
            run(scenario, out)
            results[trial] = sample_counters(out / "events.ndjson", args.defender_char)
            print(f"{trial}: {json.dumps(results[trial])}")
    print(json.dumps({"label": label, "button": args.button,
                      "approach": args.approach, "defender": args.defender,
                      "trials": results}, indent=1))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
