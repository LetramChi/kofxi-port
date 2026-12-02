#!/usr/bin/env python3
"""Diferencial: los sustitutos en C contra el guest solo.

El recomp sustituye codigo del guest por su version en C (`KOFXI_C_FUNCS`).
Cada sustitucion es un punto donde el recomp puede divergir del juego
original, y como la C se ejecuta *en lugar de* la del guest, un error de
transcripcion no se ve en el resultado: solo en la verdad.

Con `KOFXI_C_FUNCS=none` el recom arranca en **baseline solo guest**: no
sustituye nada y corre el SH-4 del propio juego. Comparando las dos pasadas
del mismo escenario se obtiene el diferencial.

La comparacion mas fuerte es la **RAM completa**: el escenario pide una
captura (`[[captures]]`) y se comparan los 16 MiB byte a byte. Cualquier
diferencia es una divergencia real de comportamiento, y la direccion dice
donde.

    # una pasada
    python3 scripts/diff_c_overrides.py --case ralf_b --ram

    # la matriz completa
    python3 scripts/diff_c_overrides.py --all --ram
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
RAM_BASE = 0x8C000000

# Cada caso es un escenario del arnés: quien ataca, contra quien, que boton,
# y las acciones extra (defensor con IA, saltos, etc.).
CASES: dict[str, dict] = {
    "ralf_b":     {"attacker": "ralf", "defender": "oswald", "button": "hp"},
    "ralf_c":     {"attacker": "ralf", "defender": "oswald", "button": "blowback"},
    "ralf_a":     {"attacker": "ralf", "defender": "oswald", "button": "lp"},
    "ralf_x":     {"attacker": "ralf", "defender": "oswald", "button": "lk"},
    "ralf_y":     {"attacker": "ralf", "defender": "oswald", "button": "hk"},
    "terry_b":    {"attacker": "terry", "defender": "shingo", "button": "hp"},
    "ash_b":      {"attacker": "ash", "defender": "shen-woo", "button": "hp"},
    "ash_x":      {"attacker": "ash", "defender": "shen-woo", "button": "lk"},
    "kyo_b":      {"attacker": "kyo", "defender": "iori", "button": "hp"},
    "kyo_c":      {"attacker": "kyo", "defender": "iori", "button": "blowback"},
    "shingo_a":   {"attacker": "shingo", "defender": "b-jenet", "button": "lp"},
    "iori_b":     {"attacker": "iori", "defender": "duo-lon", "button": "hp"},
    "king_b":     {"attacker": "king", "defender": "kim", "button": "hp"},
    "duo_lon_b":  {"attacker": "duo-lon", "defender": "duck-king", "button": "hp"},
    "con_ia":     {"attacker": "ralf", "defender": "oswald", "button": "hp", "ai": True},
    "saltar":     {"attacker": "ralf", "defender": "oswald", "button": "hp", "jump": True},
    "agacharse":  {"attacker": "ralf", "defender": "oswald", "button": "lp", "crouch": True},
    "lejos":      {"attacker": "ralf", "defender": "oswald", "button": "hp", "walk": 12},
    # Un agarre se hace con LP+LK a la vez, y el motion de un super o de un
    # dash es una secuencia de direcciones: el guion las reproduce.
    "agarre":     {"attacker": "ralf", "defender": "oswald", "button": "lp",
                   "walk": 10, "script": [(4, ["lp", "lk"])]},
    "super":      {"attacker": "ralf", "defender": "oswald", "button": "hp",
                   "script": [(2, ["down"]), (2, ["down", "right"]), (2, ["right"]),
                              (4, ["hp"])]},
    "dash":       {"attacker": "ralf", "defender": "oswald", "button": "hp",
                   "script": [(2, ["right"]), (2, ["right", "hp"])]},
    "salto_golpe": {"attacker": "ralf", "defender": "oswald", "button": "hp",
                    "script": [(6, ["up", "hp"])]},
    "abajo_golpe": {"attacker": "ralf", "defender": "oswald", "button": "hp",
                    "script": [(6, ["down", "hp"])]},
    "tras_salto": {"attacker": "ralf", "defender": "oswald", "button": "hp",
                   "script": [(6, ["up"]), (6, ["down"]), (4, ["hp"])]},
}


def scenario(spec: dict, seed: int = 1, duration: int = 200) -> str:
    attacker = spec["attacker"]
    defender = spec["defender"]
    button = spec["button"]
    walk = spec.get("walk", 6)
    # El arnés no admite personajes repetidos en un equipo, asi que los
    # suplentes se eligen del roster sin repetir.
    roster = ["ash", "oswald", "gato", "ryo", "terry", "shen-woo"]
    backups = [name for name in roster
               if name not in (attacker, defender)][:2]
    team1 = [attacker, *backups]
    team2 = [defender, *[name for name in roster
                         if name not in (attacker, defender, *backups)][:2]]
    lines = ["version = 1", f"seed = {seed}", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{team1[0]}", "{team1[1]}", "{team1[2]}"]',
             'order = "ABC"',
             "leader = 1", "", "[p2]", f'team = ["{team2[0]}", "{team2[1]}", "{team2[2]}"]',
             'order = "ABC"', "leader = 1", ""]
    if spec.get("ai"):
        lines += ["[[cpu]]", "player = 2", "at = 30", ""]
    at = 55
    for _ in range(walk):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    if spec.get("jump"):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 6",
                  'buttons = ["up"]', ""]
        at += 8
    if spec.get("crouch"):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 6",
                  'buttons = ["down"]', ""]
        at += 8
    # Guiones de entrada: cada paso es (frames, botones).  Sirven para los
    # motions (quarter circle, dash) y para los simultaneos (agarre).
    for frames, buttons in spec.get("script", []):
        joined = ", ".join(f'"{b}"' for b in buttons)
        lines += ["[[actions]]", "player = 1", f"at = {at}", f"frames = {frames}",
                  f"buttons = [{joined}]", ""]
        at += frames
    lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 4",
              f'buttons = ["{button}"]', ""]
    lines += ["[[captures]]", "at = 150", 'label = "fin"']
    return "\n".join(lines)


def run(tag: str, c_funcs: str | None, spec: dict, out_root: Path,
        duration: int) -> dict | None:
    out = out_root / tag
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "scenario.toml").write_text(scenario(spec, duration=duration))
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    if c_funcs is not None:
        env["KOFXI_C_FUNCS"] = c_funcs
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(out / "scenario.toml"),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "199", "--out", str(out / "run")],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        return None
    run_dir = out / "run"
    result: dict = {"accumulators": [], "samples": [], "ram": None}
    probe = run_dir / "uni-probe" / "events.ndjson"
    if probe.exists():
        for line in probe.open():
            try:
                event = json.loads(line)
            except json.JSONDecodeError:
                continue
            if event.get("kind") != "combat_accumulator_write":
                continue
            value = event["value"]
            signed = value - 65536 if value > 32767 else value
            result["accumulators"].append((event["field"], signed))
    for line in (run_dir / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") != "sample":
            continue
        for player in event["players"]:
            result["samples"].append((player["player"], player["actionID"],
                                      player["x"], player["health"],
                                      player["stun"], player["guard"]))
    captures = sorted(run_dir.glob("capture-*.ram"))
    if captures:
        result["ram"] = captures[0].read_bytes()
        # La captura son 16 MiB por pasada: se borra en cuanto se ha ledo
        # para que la matriz quepa en el disco temporal.
        for capture in captures:
            capture.unlink()
    return result


def compare(tag: str, with_c: dict, guest: dict) -> tuple[bool, list[int]]:
    same = True
    diffs: list[int] = []
    if with_c["accumulators"] != guest["accumulators"]:
        same = False
    samples_c, samples_g = with_c["samples"], guest["samples"]
    if len(samples_c) != len(samples_g) or any(a != b for a, b in zip(samples_c, samples_g)):
        same = False
    if with_c["ram"] and guest["ram"]:
        a, b = with_c["ram"], guest["ram"]
        if len(a) != len(b):
            same = False
        else:
            diffs = [i for i in range(len(a)) if a[i] != b[i]]
            if diffs:
                same = False
    return same, diffs


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--case", help="nombre del caso (ver la tabla del modulo)")
    ap.add_argument("--all", action="store_true", help="todos los casos")
    ap.add_argument("--ram", action="store_true",
                    help="comparar tambien la captura de RAM completa")
    ap.add_argument("--duration", type=int, default=200)
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/diff_c_overrides"))
    args = ap.parse_args()

    if args.all:
        names = list(CASES)
    elif args.case:
        names = [args.case]
    else:
        names = ["ralf_b"]
    failures = 0
    for name in names:
        spec = CASES[name]
        with_c = run(f"{name}_con_c", None, spec, args.out_root, args.duration)
        guest = run(f"{name}_solo_guest", "none", spec, args.out_root, args.duration)
        if with_c is None or guest is None:
            print(f"{name:12s} la ejecucion fallo")
            failures += 1
            continue
        same, diffs = compare(name, with_c, guest)
        print(f"{name:12s} {'OK' if same else 'DIFIERE':8s} "
              f"acumuladores C={with_c['accumulators']} guest={guest['accumulators']}")
        if diffs:
            regions = Counter(addr & ~0xFFF for addr in diffs)
            for base, count in sorted(regions.items(), key=lambda kv: -kv[1])[:8]:
                print(f"             0x{RAM_BASE + base:08X}: {count} bytes distintos")
        if not same:
            failures += 1
    print("resultado:", "todo igual" if failures == 0 else f"{failures} caso(s) con diferencias")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
