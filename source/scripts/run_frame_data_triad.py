#!/usr/bin/env python3
"""Mide una triada de accion (whiff/hit/bloqueo) en el recomp, headless.

Genera los tres escenarios de versus de un golpe controlado, los corre con la
sonda UNI nativa, deriva el `analysis.json` de cada traza y llama al analizador
de triadas (`scripts/analyze_recomp_versus_trials.py`), que exige que la accion
pedida aparezca en las tres corridas y que no aparezca ninguna otra.

Los contadores que se publican (vida, stun, guardia) son observaciones de esas
condiciones, no parametros universales de la movida: el receptor, la distancia
y el estado del rival cambian el resultado.

Uso:
    python3 scripts/run_frame_data_triad.py --action 88 --button a --approach 44
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts/run_recomp_versus.py"
ANALYZER = ROOT / "scripts/analyze_recomp_versus_trials.py"
UNI_ANALYZER = ROOT / "scripts/analyze_recomp_uni.py"

TEMPLATE = """version = 1
seed = {seed}
duration_frames = {duration}
boot_timeout_frames = 12000

# Triada generada por scripts/run_frame_data_triad.py para la accion {action}.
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
{extra}
[[captures]]
at = 90
label = "{label}"
"""

BLOCK = """
[[actions]]
player = 2
at = {block_at}
frames = 28
buttons = ["right"]
"""

WHIFF = """
[[actions]]
player = 2
at = 60
frames = 10
buttons = ["up"]
"""


def write_scenario(path: Path, action: int, button: str, approach: int, defender: str,
                   seed: int, duration: int, trial: str, block_at: int = 74) -> None:
    extra = {"hit": "", "block": BLOCK.format(block_at=block_at), "whiff": WHIFF}[trial]
    comment = {
        "hit": "Aproximacion y golpe; el rival queda neutral.",
        "block": "Aproximacion y golpe; el rival aguanta atras.",
        "whiff": "Aproximacion y golpe; el rival salta antes para no tocarlo.",
    }[trial]
    path.write_text(TEMPLATE.format(action=action, button=button, approach=approach,
                                    defender=defender, seed=seed, duration=duration,
                                    extra=extra, comment=comment, label=f"triad-{trial}"))


def run_trial(scenario: Path, out: Path, uni: Path | None) -> Path:
    command = [sys.executable, str(RUNNER), "--headless", "--scenario", str(scenario),
               "--out", str(out)]
    if uni is not None:
        command += ["--uni-probe", str(uni), "--uni-first", "0", "--uni-last", "140"]
    proc = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    if proc.returncode != 0:
        raise SystemExit(f"{scenario.name}: la corrida fallo\n{proc.stdout}\n{proc.stderr}")
    if uni is not None:
        analysis = subprocess.run(
            [sys.executable, str(UNI_ANALYZER), str(out / "uni-probe"),
             "--mapped", str(ROOT / "docs/research/uni-mapped/0004_0000.UNI.mapped.json")],
            cwd=ROOT, capture_output=True, text=True)
        if analysis.returncode != 0:
            raise SystemExit(f"{scenario.name}: el analisis nativo fallo\n{analysis.stdout}\n{analysis.stderr}")
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--action", type=int, required=True)
    parser.add_argument("--button", required=True, help="boton del escenario (lp=LP, hp=HP, lk=LK, hk=HK)")
    parser.add_argument("--approach", type=int, default=44, help="frames de aproximacion")
    parser.add_argument("--defender", default="kim")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--duration", type=int, default=600)
    parser.add_argument("--block-at", type=int, default=74,
                        help="frame en que el rival empieza a mantener atras")
    parser.add_argument("--out-root", type=Path, default=ROOT / "artifacts/versus")
    parser.add_argument("--out", type=Path, required=True, help="informe JSON de la triada")
    parser.add_argument("--uni", type=Path, default=ROOT / "fs_extracted/0004_0000.UNI")
    parser.add_argument("--label", default=None, help="prefijo de los directorios de corrida")
    args = parser.parse_args()
    label = args.label or f"fd-{args.action}-{args.defender}-a{args.approach}"
    trials = {}
    with tempfile.TemporaryDirectory() as tmp:
        for trial in ("whiff", "hit", "block"):
            scenario = Path(tmp) / f"{trial}.toml"
            write_scenario(scenario, args.action, args.button, args.approach,
                           args.defender, args.seed, args.duration, trial, args.block_at)
            out = args.out_root / f"{label}-{trial}"
            if out.exists():
                raise SystemExit(f"{out} ya existe; borralo o cambia --label")
            run_trial(scenario, out, args.uni)
            trials[trial] = out
    command = [sys.executable, str(ANALYZER), "--action", str(args.action)]
    for trial, path in trials.items():
        command += ["--trial", f"{trial}={path}"]
    command += ["--out", str(args.out)]
    proc = subprocess.run(command, cwd=ROOT, text=True)
    if proc.returncode not in (0, 2):
        raise SystemExit(f"el analizador de triadas fallo ({proc.returncode})")
    report = json.loads(args.out.read_text())
    report["conditions"] = {"button": args.button, "approach_frames": args.approach,
                             "defender": args.defender, "seed": args.seed,
                             "duration_frames": args.duration,
                             "block_start_frame": args.block_at,
                             "scenario_template": "scripts/run_frame_data_triad.py"}
    args.out.write_text(json.dumps(report, indent=2) + "\n")
    print("estado:", report["status"])
    for row in report["trials"]:
        counters = {k: v["decrease"] for k, v in row["counters"].items()}
        print(f"  {row['expected_outcome']:6} -> {row['outcome']:6} {counters}")
    return proc.returncode


if __name__ == "__main__":
    raise SystemExit(main())
