#!/usr/bin/env python3
"""Traza quién lee la salida del canal de extras de Sec10.

Los handlers de nibble escriben en la estructura del actor (`aux`): los
offsets `aux+24`, `+32`, `+40` y `+52` son `actor+0x18`, `actor+0x20`,
`actor+0x28` y `actor+0x34`. Este script lanza un escenario con el observador
de lecturas del guest (`KOFXI_UNI_READ_RANGE`) sobre ese rango y agrupa las
lecturas por PC y por offset del actor.

El puntero del actor se lee del propio muestreo del versus, así que no hay
que adivinarlo: el primer `sample` da `players[i].object`.

    python3 scripts/probe_extra_output_reads.py --attacker ralf --defender oswald
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# El rango que se pide al observador: desde actor+0x18 hasta actor+0x38, que
# cubre los ocho campos de salida del canal más los flags de eje.
OUTPUT_FROM = 0x18
OUTPUT_TO = 0x38


def scenario(attacker: str, defender: str, button: str, normal_at: int,
             duration: int, seed: int) -> str:
    lines = ["version = 1", f"seed = {seed}", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{attacker}", "ash", "oswald"]', 'order = "ABC"',
             "leader = 1", "", "[p2]", f'team = ["{defender}", "gato", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    at = 55
    for _ in range(6):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    lines += ["[[actions]]", "player = 1", f"at = {normal_at}", "frames = 4",
              f'buttons = ["{button}"]', ""]
    return "\n".join(lines)


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--attacker", default="ralf")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="hp")
    ap.add_argument("--normal-at", type=int, default=76)
    ap.add_argument("--duration", type=int, default=200)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/extra_reads"))
    args = ap.parse_args()

    # Los punteros de actor son deterministas para este escenario, pero se
    # confirman con una pasada previa sin observador de lecturas.
    args.out_root.mkdir(parents=True, exist_ok=True)
    scenario_path = args.out_root / "scenario.toml"
    scenario_path.write_text(scenario(args.attacker, args.defender, args.button,
                                      args.normal_at, args.duration, args.seed))
    out = args.out_root / "run"
    if out.exists():
        shutil.rmtree(out)
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(scenario_path),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "199", "--out", str(out)],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        print("la ejecución falló", file=sys.stderr)
        print(proc.stdout[-500:], proc.stderr[-500:], file=sys.stderr)
        return 1
    actors: dict[int, int] = {}
    for line in (out / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") == "sample":
            for player in event["players"]:
                actors[player["player"]] = player["object"] & 0xFFFFFF
            break
    print("actores:", {k: hex(v) for k, v in actors.items()})

    # Segunda pasada con el observador de lecturas sobre el actor principal.
    env["KOFXI_UNI_READ_RANGE"] = (
        f"{actors[1] + OUTPUT_FROM:x}:{actors[1] + OUTPUT_TO:x}")
    out2 = args.out_root / "run-reads"
    if out2.exists():
        shutil.rmtree(out2)
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(scenario_path),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "199", "--out", str(out2)],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        print("la ejecución con lecturas falló", file=sys.stderr)
        print(proc.stdout[-500:], proc.stderr[-500:], file=sys.stderr)
        return 1

    pairs: Counter = Counter()
    for line in (out2 / "uni-probe" / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") != "read_range":
            continue
        address = event["address"] & 0xFFFFFF
        for player, base in actors.items():
            if base <= address < base + 0x600:
                pairs[(event["read_pc"], player, address - base, event["size"])] += 1
    print(f"{'PC':>12} {'actor':>6} {'offset':>8} {'sz':>3} {'lecturas':>9}")
    for (pc, player, offset, size), count in sorted(
            pairs.items(), key=lambda kv: (kv[0][2], kv[0][0])):
        print(f"  0x{pc:08X}    P{player}   +0x{offset:03X}   {size:2d}   {count:7d}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
