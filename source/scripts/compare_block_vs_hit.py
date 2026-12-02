#!/usr/bin/env python3
"""Par A/B: el mismo golpe, bloqueado y sin bloquear.

Manda al defensor a mantener "atras" o no, y compara la vida perdida y la
duracion de la reaccion.  Es lo que separa el block damage del hit damage y
el blockstun del hitstun.
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts/run_recomp_versus.py"


def scenario(attacker: str, defender: str, button: str, block: bool,
             normal_at: int, duration: int) -> str:
    lines = ["version = 1", "seed = 1", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{attacker}", "ash", "oswald"]', 'order = "ABC"',
             "leader = 1", "", "[p2]", f'team = ["{defender}", "terry", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    if block:
        lines += ["[[actions]]", "player = 2", "at = 40", "frames = 140",
                  'buttons = ["left"]', ""]
    at = 55
    for _ in range(6):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    lines += ["[[actions]]", "player = 1", f"at = {normal_at}", "frames = 4",
              f'buttons = ["{button}"]', ""]
    return "\n".join(lines)


def analyse(samples: list[dict]) -> dict:
    hp0 = None
    for row in samples:
        players = row.get("players") or []
        if len(players) < 2:
            continue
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
    return {"reaction": reaction,
            "reaction_length": (reaction_end - reaction[0]) if (reaction and reaction_end) else None,
            "damage": damage, "hp0": hp0}


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--attacker", default="ralf")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="hp")
    ap.add_argument("--normal-at", type=int, default=76)
    ap.add_argument("--duration", type=int, default=200)
    ap.add_argument("--out-root", type=Path, default=Path("/tmp/opencode/ab"))
    args = ap.parse_args()
    args.out_root.mkdir(parents=True, exist_ok=True)
    for block in (True, False):
        sc = args.out_root / f"s-{int(block)}.toml"
        sc.write_text(scenario(args.attacker, args.defender, args.button, block,
                               args.normal_at, args.duration))
        out = args.out_root / f"run-{int(block)}"
        if out.exists():
            shutil.rmtree(out)
        proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                               "--scenario", str(sc), "--out", str(out)],
                              cwd=ROOT, capture_output=True, text=True)
        if proc.returncode != 0:
            print(f"  bloqueado={block}: la corrida fallo")
            print(proc.stdout[-400:], proc.stderr[-400:])
            continue
        samples = [json.loads(l) for l in (out / "events.ndjson").open()
                   if '"kind":"sample"' in l]
        r = analyse(samples)
        print(f"  bloqueado={str(block):5s}: dano={r['damage']}  reaccion={r['reaction']}  "
              f"duracion={r['reaction_length']} frames")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
