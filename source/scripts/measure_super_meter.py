#!/usr/bin/env python3
"""Mide la barra de super (skill bar) de los dos lados.

La barra vive en el **bloque de equipo**, en el offset **0x38** (relativo a
`0x8C27CBA4 + lado×0x1F8`), que es donde el visor lee la vida, el stun y la
guardia. Se mide con la traza de recursos de equipo
(`KOFXI_UNI_TEAM_RESOURCE_TRACE=1`).

Reglas medidas (ver docs/research/runtime/super-meter-2026-10-22.md):

- un normal que conecta (hit **o** bloqueo) da al atacante el **daño base**
  del golpe y +1 al defensor;
- el **taunt** (acción 270, botón `start`) da **+16 al oponente**.

    python3 scripts/measure_super_meter.py --case hit
    python3 scripts/measure_super_meter.py --all
"""
from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
METER_OFFSET = 0x38

BASE_LINES = [
    "version = 1", "seed = 3", "duration_frames = 220",
    "boot_timeout_frames = 40000", "",
    "[p1]", 'team = ["ralf", "terry", "shen-woo"]', 'order = "ABC"', "leader = 1", "",
    "[p2]", 'team = ["oswald", "gato", "ryo"]', 'order = "ABC"', "leader = 1", "",
]


def walk(count: int) -> list[str]:
    lines = []
    at = 55
    for _ in range(count):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    return lines


CASES: dict[str, list[str]] = {
    "idle": [],
    "hit": walk(7) + ["[[actions]]", "player = 1", "at = 69", "frames = 4",
                    'buttons = ["hp"]', ""],
    # El defensor mantiene la espalda en una ventana que cubre el contacto
    # (la receta de scripts/measure_block.py) y el atacante golpea cerca.
    "blocked": walk(21) + ["[[actions]]", "player = 2", "at = 94", "frames = 16",
                          'buttons = ["right"]', "",
                          "[[actions]]", "player = 1", "at = 100", "frames = 4",
                          'buttons = ["hp"]', ""],
    "taunt_p1": ["[[actions]]", "player = 1", "at = 70", "frames = 6",
                  'buttons = ["start"]', ""],
    "taunt_p2": ["[[actions]]", "player = 2", "at = 70", "frames = 6",
                  'buttons = ["start"]', ""],
    "super_p1": ["[[actions]]", "player = 1", "at = 60", "frames = 2",
                 'buttons = ["down"]', "",
                 "[[actions]]", "player = 1", "at = 62", "frames = 2",
                 'buttons = ["down", "right"]', "",
                 "[[actions]]", "player = 1", "at = 64", "frames = 2",
                 'buttons = ["right"]', "",
                 "[[actions]]", "player = 1", "at = 66", "frames = 4",
                 'buttons = ["hp"]', ""],
}


def measure(name: str, out_root: Path) -> dict | None:
    out = out_root / name
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "scenario.toml").write_text("\n".join(BASE_LINES + CASES[name]))
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    env["KOFXI_UNI_TEAM_RESOURCE_TRACE"] = "1"
    env["KOFXI_C_DAMAGE_TRACE"] = "1"
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(out / "scenario.toml"),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "219", "--out", str(out / "run")],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        return None
    run_dir = out / "run"
    meter: dict[int, list[tuple[int, int]]] = defaultdict(list)
    probe = run_dir / "uni-probe" / "events.ndjson"
    if probe.exists():
        for line in probe.open():
            try:
                event = json.loads(line)
            except json.JSONDecodeError:
                continue
            if event.get("kind") != "team_resource_write":
                continue
            if event["field_offset"] != METER_OFFSET:
                continue
            meter[event["side"]].append((event["frame"], event["new_value"]))
    damage = []
    for line in (run_dir / "stderr.txt").read_text().splitlines():
        match = re.search(r"kofxi damage components: base=(-?\d+)", line)
        if match:
            damage.append(int(match.group(1)))
    return {"meter": meter, "damage": damage}


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--case", choices=sorted(CASES))
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/super_meter"))
    args = ap.parse_args()
    names = sorted(CASES) if args.all else [args.case or "hit"]
    for name in names:
        data = measure(name, args.out_root)
        if data is None:
            print(f"{name:10s} la ejecución falló")
            continue
        print(f"--- {name}   (daño base medido: {data['damage'][:3]})")
        for side, rows in sorted(data["meter"].items()):
            changes = []
            previous = None
            for frame, value in rows:
                if value != previous:
                    changes.append((frame, value))
                    previous = value
            print(f"    lado {side}: " +
                  "  ".join(f"f{frame}={value}" for frame, value in changes[:10]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
