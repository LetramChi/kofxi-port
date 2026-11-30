#!/usr/bin/env python3
"""Mide el block damage y el blockstun de un golpe bloqueado.

El defensor (P2) SOSTIENE ATRÁS para bloquear y el atacante (P1) hace un
golpe.  Se lee la vida del defensor (block damage) y los frames que pasa en
la acción de hitstun (blockstun).

Uso:
    python3 scripts/measure_block_stun.py --attacker kula --button b --scenario /tmp/x.toml
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts/run_recomp_versus.py"


def scenario(attacker: str, defender: str, button: str, normal_at: int,
             approach_at: int, duration: int) -> str:
    lines = ["version = 1", "seed = 1", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{attacker}", "ash", "oswald"]', 'order = "ABC"',
             "leader = 1", "", "[p2]", f'team = ["{defender}", "terry", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    # el defensor bloquea desde antes
    lines += ["[[actions]]", "player = 2", "at = 40", "frames = 140",
              'buttons = ["left"]', ""]
    # el atacante se acerca con toques a la derecha
    at = approach_at
    for _ in range(6):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    # y golpea
    lines += ["[[actions]]", "player = 1", f"at = {normal_at}", "frames = 4",
              f'buttons = ["{button}"]', ""]
    return "\n".join(lines)


def run(scenario_path: Path, out: Path) -> dict:
    if out.exists():
        shutil.rmtree(out)
    proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                           "--scenario", str(scenario_path), "--out", str(out)],
                          cwd=ROOT, capture_output=True, text=True)
    if proc.returncode != 0:
        raise SystemExit(f"la corrida fallo:\n{proc.stdout}\n{proc.stderr}")
    samples = []
    for line in (out / "events.ndjson").open():
        row = json.loads(line)
        if row.get("kind") == "sample":
            samples.append(row)
    return {"samples": samples}


def analyse(samples: list[dict]) -> dict:
    """El block damage (vida perdida) y el blockstun (frames de hitstun)."""
    hp0 = None
    for row in samples:
        players = row.get("players") or []
        if len(players) < 2:
            continue
        if hp0 is None:
            hp0 = players[1].get("health")
        break
    reaction = None
    reaction_end = None
    damage = None
    for row in samples:
        players = row.get("players") or []
        if len(players) < 2:
            continue
        ff = row.get("fight_frame")
        act = players[1].get("actionID")
        hp = players[1].get("health")
        if act not in (0, 1) and reaction is None:
            reaction = (ff, act, hp)
            if damage is None and hp0 is not None:
                damage = hp0 - hp
        if reaction and act in (0, 1) and reaction_end is None:
            reaction_end = ff
    stun = (reaction_end - reaction[0]) if (reaction and reaction_end) else None
    return {"reaction": reaction, "reaction_end": reaction_end,
            "blockstun": stun, "block_damage": damage}


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--attacker", default="kula")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="hp")
    ap.add_argument("--normal-at", type=int, default=76)
    ap.add_argument("--approach-at", type=int, default=55)
    ap.add_argument("--duration", type=int, default=200)
    ap.add_argument("--out-root", type=Path, default=Path("/tmp/opencode/blockruns"))
    args = ap.parse_args()
    args.out_root.mkdir(parents=True, exist_ok=True)
    sc = args.out_root / "s.toml"
    sc.write_text(scenario(args.attacker, args.defender, args.button,
                          args.normal_at, args.approach_at, args.duration))
    out = args.out_root / "run"
    result = analyse(run(sc, out)["samples"])
    print(json.dumps(result, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
