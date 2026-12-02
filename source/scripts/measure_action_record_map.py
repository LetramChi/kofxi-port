#!/usr/bin/env python3
"""Mide el mapa real acción → registro de daño, por personaje.

El visor usa `damage_record_table(uni)`: la segunda tabla de la Sec17, que el
parser extrae con una heurística. Resultó que **no es el mapa que usa el
juego**: el guest elige el registro a partir del descriptor del ataque
(`word(descriptor + 454)`), que es por personaje y por hitbox. Para 31 de 40
personajes la heurística coincide en la acción probada; con momoko no (el
juego usa el registro 9, la tabla dice 13).

Este script mide el mapa real: **scripta motions** (quarter circle, dp, dash,
down-down) con los tres botones de ataque, que dan acciones muy distintas del
personaje, y recoge de cada golpe la acción del atacante y el registro que el
guest usó (el evento del probe lo trae: `formula_context.parameter_index`).

    python3 scripts/measure_action_record_map.py --character ralf
    python3 scripts/measure_action_record_map.py --all --jobs 3
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile, damage_record_table, param_records  # noqa: E402
from uni_combat_tables import NAME_TO_ID, ROSTER_NAMES, UNI_FILES  # noqa: E402


def motions() -> list[tuple[str, list[list[str]]]]:
    """Los motions que se pueden scriptear, con sus pasos de entrada."""
    steps = {
        "623": [["down"], ["down", "right"], ["right"]],
        "214": [["down"], ["down", "left"], ["left"]],
        "236": [["right"], ["right"]],
        "66":  [["down"], ["down"]],
        "44":  [["left"], ["left"]],
    }
    plan = []
    for name, steps_list in steps.items():
        for button in ("lp", "hp", "blowback"):
            steps = [list(s) for s in steps_list] + [[button]]
            plan.append((f"{name}{button}", steps))
    return plan


def scenario(character: str, duration: int = 400) -> str:
    """Un normal a varias distancias: da acciones cercanas y lejanas.

    El motion se descarta aqui: a distancia de normal los especiales no
    llegan, y el objetivo es cubrir el mapa de las acciones que el visor
    muestra (los normales y sus variantes).
    """
    lines = ["version = 1", "seed = 5", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{character}", "terry", "shen-woo"]',
             'order = "ABC"', "leader = 1", "",
             "[p2]", 'team = ["oswald", "gato", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    at = 55
    for taps, button in ((7, "hp"), (0, "hp"), (4, "hp"), (4, "blowback"), (7, "blowback"),
                          (4, "lp"), (7, "lp"), (2, "lp"), (9, "hp")):
        for _ in range(taps):
            lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                      'buttons = ["right"]', ""]
            at += 2
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 4",
                  f'buttons = ["{button}"]', ""]
        at += 20
    return "\n".join(lines)


def measure(character: str, out_root: Path, duration: int) -> dict:
    out = out_root / character
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "scenario.toml").write_text(scenario(character, duration))
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(out / "scenario.toml"),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", str(duration - 1),
         "--out", str(out / "run")],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        return {"error": "la ejecución falló"}
    run_dir = out / "run"
    action_at: dict[int, int] = {}
    for line in (run_dir / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") != "sample":
            continue
        action_at[event["frame"]] = event["players"][0]["actionID"]
    pairs: dict[int, set[int]] = defaultdict(set)
    probe = run_dir / "uni-probe" / "events.ndjson"
    if probe.exists():
        for line in probe.open():
            try:
                event = json.loads(line)
            except json.JSONDecodeError:
                continue
            if event.get("kind") != "combat_accumulator_write":
                continue
            if event.get("field") != "health":
                continue
            context = event.get("formula_context") or {}
            record = context.get("parameter_index")
            if record is None:
                continue
            frame = event["frame"]
            action = None
            for candidate in range(frame, frame - 6, -1):
                if candidate in action_at:
                    act = action_at[candidate]
                    if act != 0xFFFF:
                        action = act
                        break
            if action is not None:
                pairs[action].add(record)
    return {"pairs": {str(k): sorted(v) for k, v in pairs.items()}}


def main() -> int:
    import argparse
    import concurrent.futures as cf
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--character")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--duration", type=int, default=600)
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/action_map"))
    ap.add_argument("--save", type=Path,
                    help="guarda los pares medidos como JSON (artefacto durable)")
    args = ap.parse_args()
    names = ROSTER_NAMES if args.all else [args.character or "ralf"]

    def job(name: str):
        return name, measure(name, args.out_root, args.duration)

    with cf.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        results = list(pool.map(job, names))

    total = mismatches = 0
    pairs: dict[str, dict[str, list[int]]] = {}
    for name, data in results:
        if "error" in data:
            print(f"{name:12s} {data['error']}")
            continue
        uni = UNIFile.parse(
            (Path("fs_extracted") / UNI_FILES[NAME_TO_ID[name]]).read_bytes())
        table = damage_record_table(uni)
        records = param_records(uni)
        print(f"--- {name}")
        pairs[name] = {}
        for action, used in sorted(data["pairs"].items(), key=lambda kv: int(kv[0])):
            action = int(action)
            static = table[action] if action < len(table) else None
            pairs[name][str(action)] = used
            for record in used:
                base = records[record * 18 + 3] if record * 18 + 3 < len(records) else None
                total += 1
                flag = "" if static == record else "   <-- DIFIERE"
                if static != record:
                    mismatches += 1
                print(f"    acción {action:4d}: juego={record:3d} (base {base})  "
                      f"tabla={static}{flag}")
    print(f"\npares: {total}  divergencias: {mismatches}")
    if args.save:
        args.save.parent.mkdir(parents=True, exist_ok=True)
        args.save.write_text(json.dumps(pairs, indent=2, sort_keys=True) + "\n")
        print(f"pares guardados en {args.save}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
