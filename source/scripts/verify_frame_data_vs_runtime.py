#!/usr/bin/env python3
"""Verifica el frame data del visor contra el runtime, personaje a personaje.

El visor muestra, por acción, el **daño base** (el campo 0x02 del registro que
elige la acción) y el **hitstun** (el campo 0x06). Los dos salen de ficheros
UNI, sin ejecutar el juego, y por eso conviene contrastarlos con lo que el
guest hace de verdad.

El escenario es el mismo para todos: el personaje ataca a Oswald con el
botón `b`. La traza de daño (`KOFXI_C_DAMAGE_TRACE=1`) imprime el `base` que
el guest calcula, y los acumuladores de combate dan el stun aplicado.

    python3 scripts/verify_frame_data_vs_runtime.py --characters ralf terry
    python3 scripts/verify_frame_data_vs_runtime.py --all
"""
from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile, damage_record_table, param_records  # noqa: E402
from uni_combat_tables import NAME_TO_ID, ROSTER_NAMES, UNI_FILES  # noqa: E402

COMPONENTS = re.compile(r"kofxi damage components: base=(-?\d+) parameter_byte=(\d+)")


def scenario(attacker: str, defender: str, button: str, normal_at: int = 76,
             duration: int = 200, seed: int = 1, walk: int = 6) -> str:
    roster = ["ash", "oswald", "gato", "ryo", "terry", "shen-woo"]
    backups = [name for name in roster if name not in (attacker, defender)][:2]
    team1 = [attacker, *backups]
    team2 = [defender, *[n for n in roster if n not in (attacker, defender, *backups)][:2]]
    lines = ["version = 1", f"seed = {seed}", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{team1[0]}", "{team1[1]}", "{team1[2]}"]',
             'order = "ABC"', "leader = 1", "",
             "[p2]", f'team = ["{team2[0]}", "{team2[1]}", "{team2[2]}"]',
             'order = "ABC"', "leader = 1", ""]
    at = 55
    for _ in range(walk):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    lines += ["[[actions]]", "player = 1", f"at = {normal_at}", "frames = 4",
              f'buttons = ["{button}"]', ""]
    return "\n".join(lines)


def static_values(character: str, action: int) -> tuple[int | None, int | None]:
    uni = UNIFile.parse(
        (Path("fs_extracted") / UNI_FILES[NAME_TO_ID[character]]).read_bytes())
    table = damage_record_table(uni)
    records = param_records(uni)
    if action is None or action >= len(table):
        return None, None
    record = table[action]
    if record * 18 + 7 >= len(records):
        return None, None
    return records[record * 18 + 3], records[record * 18 + 7]


def measure(character: str, defender: str, button: str, out_root: Path,
            walks: tuple[int, ...] = (6, 8, 10, 4, 12)) -> dict | None:
    """Prueba varias aproximaciones: no todos los personajes llegan igual."""
    for walk in walks:
        data = _measure_once(character, defender, button, out_root, walk)
        if data and data.get("base") is not None:
            data["walk"] = walk
            return data
    return data


def _measure_once(character: str, defender: str, button: str, out_root: Path,
                  walk: int) -> dict | None:
    out = out_root / character
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "scenario.toml").write_text(
        scenario(character, defender, button, walk=walk))
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    env["KOFXI_C_DAMAGE_TRACE"] = "1"
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(out / "scenario.toml"),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "199", "--out", str(out / "run")],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        return None
    run_dir = out / "run"
    samples: dict[int, dict] = {}
    for line in (run_dir / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") == "sample":
            samples[event["frame"]] = event
    hit_frame = None
    stun = None
    for line in (run_dir / "uni-probe" / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") != "combat_accumulator_write":
            continue
        if event.get("field") == "health":
            hit_frame = event["frame"]
        if event.get("field") == "stun" and stun is None:
            value = event["value"]
            stun = value - 65536 if value > 32767 else value
    base = None
    for line in (run_dir / "stderr.txt").read_text().splitlines():
        match = COMPONENTS.search(line)
        if match:
            base = int(match.group(1))
    action = None
    if hit_frame is not None and samples:
        earlier = [key for key in samples if key <= hit_frame + 2]
        if earlier:
            action = samples[max(earlier)]["players"][0]["actionID"]
    return {"action": action, "base": base, "stun": stun}


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--characters", nargs="+", default=["ralf", "terry", "kyo"])
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="hp")
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/frame_data_check"))
    ap.add_argument("--jobs", type=int, default=4)
    args = ap.parse_args()
    names = ROSTER_NAMES if args.all else args.characters

    import concurrent.futures as cf
    with cf.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        results = list(pool.map(
            lambda n: (n, measure(n, args.defender, args.button, args.out_root)),
            names))

    failures = 0
    for name, data in results:
        if data is None:
            print(f"{name:12s} la ejecución falló")
            failures += 1
            continue
        if data.get("base") is None:
            print(f"{name:12s} sin contacto: el golpe no llega "
                  f"(ninguna aproximación sirve)")
            continue
        action = data["action"]
        static_damage, static_stun = static_values(name, action)
        base = data["base"]
        stun = data["stun"]
        ok_damage = base is not None and static_damage is not None and base == static_damage
        ok_stun = stun is not None and static_stun is not None and abs(stun) == static_stun
        if not (ok_damage and ok_stun):
            failures += 1
        print(f"{name:12s} acción {str(action):>4}  daño base runtime={base} "
              f"UNI={static_damage} {'OK' if ok_damage else 'DIFIERE'}   "
              f"stun runtime={stun} UNI={static_stun} {'OK' if ok_stun else 'DIFIERE'}")
    print("resultado:", "todo igual" if failures == 0 else f"{failures} con diferencias")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
