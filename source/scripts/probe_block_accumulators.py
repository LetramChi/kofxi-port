#!/usr/bin/env python3
"""A/B con la sonda UNI: el mismo golpe, bloqueado y sin bloquear.

Lee los acumuladores de combate (`health`, `stun`, `guard`) que escribe el
guest en el actor del receptor, que es donde queda el blockstun.
"""
from __future__ import annotations

import json
import os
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
             "leader = 1", "", "[p2]", f'team = ["{defender}", "gato", "ryo"]',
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


def accumulators(out: Path) -> list[dict]:
    events = out / "uni-probe" / "events.ndjson"
    rows = []
    if not events.exists():
        return rows
    for line in events.open():
        if '"combat_accumulator_write"' not in line:
            continue
        e = json.loads(line)
        ctx = e.get("formula_context") or {}
        rows.append({"frame": e["frame"], "field": e.get("field"),
                     "old": e.get("old_value"), "new": e.get("value"),
                     "mode": ctx.get("mode"), "object": e.get("object")})
    return rows


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--attacker", default="ralf")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="hp")
    ap.add_argument("--normal-at", type=int, default=76)
    ap.add_argument("--duration", type=int, default=200)
    ap.add_argument("--out-root", type=Path, default=Path("/tmp/opencode/abprobe"))
    args = ap.parse_args()
    args.out_root.mkdir(parents=True, exist_ok=True)
    for block in (True, False):
        sc = args.out_root / f"s-{int(block)}.toml"
        sc.write_text(scenario(args.attacker, args.defender, args.button, block,
                               args.normal_at, args.duration))
        out = args.out_root / f"run-{int(block)}"
        if out.exists():
            shutil.rmtree(out)
        env = dict(os.environ)
        env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
        proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                               "--scenario", str(sc),
                               "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
                               "--uni-first", "0", "--uni-last", "199",
                               "--out", str(out)],
                              cwd=ROOT, capture_output=True, text=True, env=env)
        if proc.returncode != 0:
            print(f"bloqueado={block}: fallo\n{proc.stdout[-400:]}{proc.stderr[-400:]}")
            continue
        print(f"=== bloqueado={block}")
        for row in accumulators(out):
            value = row["new"]
            signed = value - 65536 if value > 32767 else value
            print(f"   f{row['frame']:5d} {row['field']:7s} {row['old']:>6} -> "
                  f"{value:>6} ({signed:>5})  mode={row['mode']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
