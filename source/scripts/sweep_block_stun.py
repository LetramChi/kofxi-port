#!/usr/bin/env python3
"""Mide el block damage y el blockstun de varios atacantes.

El blockstun es la diferencia entre el stun acumulado bloqueado y el libre
con el mismo golpe: la sonda UNI registra las escrituras del guest a los
acumuladores de combate del receptor (`health`, `stun`, `guard`).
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
UNI = {
    "ralf": "0044_0014.UNI", "kula": "0060_001C.UNI", "shen-woo": "0008_0002.UNI",
    "kyo": "0064_001E.UNI", "ash": "0004_0000.UNI", "k-prime": "0058_001B.UNI",
    "terry": "0036_0010.UNI", "oswald": "0006_0001.UNI", "iori": "0066_001F.UNI",
    "shingo": "0068_0020.UNI", "gato": "0030_000D.UNI", "tizoc": "0032_000E.UNI",
    "kim": "0034_000F.UNI", "duck-king": "0038_0011.UNI", "ryo": "0040_0012.UNI",
    "yuri": "0042_0013.UNI", "king": "0044_0014.UNI", "b-jenet": "0046_0015.UNI",
    "eiji": "0076_0024.UNI", "shermie": "0078_0025.UNI", "sagat": "0080_0026.UNI",
    "yashiro": "0082_0027.UNI", "athena": "0050_0017.UNI", "elsa": "0052_0018.UNI",
    "bennett": "0054_0019.UNI", "krohnen": "0056_001A.UNI", "maxima": "0062_001D.UNI",
    "adolf": "0070_0021.UNI", "gai": "006A_001C.UNI", "shion": "007E_0026.UNI",
    "jyazu": "0074_0023.UNI", "silber": "0072_0022.UNI", "adelheid": "0072_0022.UNI",
    "hayate": "0070_0021.UNI", "magaki": "0082_0027.UNI", "benimaru": "0012_0004.UNI",
    "duo-lon": "0010_0003.UNI", "elisabeth": "0008_0002.UNI", "k-dash": "0034_000F.UNI",
    "whip": "0038_0011.UNI", "kensou": "0050_0017.UNI", "momoko": "0052_0018.UNI",
    "vanessa": "0054_0019.UNI", "mary": "0056_001A.UNI", "ramon": "0062_001D.UNI",
    "malin": "0064_001E.UNI", "kasumi": "0066_001F.UNI",
}


def scenario(attacker: str, defender: str, button: str, block: bool,
             normal_at: int, duration: int, approach: int = 45) -> str:
    lines = ["version = 1", "seed = 1", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{attacker}", "ash", "oswald"]', 'order = "ABC"',
             "leader = 1", "", "[p2]", f'team = ["{defender}", "terry", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    if block:
        lines += ["[[actions]]", "player = 2", "at = 40", "frames = 140",
                  'buttons = ["left"]', ""]
    else:
        # sin bloqueo el P2 es controlado por la IA y huye: se le apaga la
        # IA para que se quede quieto y el control sea justo
        lines += ["[[cpu]]", "player = 2", "at = 30", ""]
    at = 45
    # el defensor sin bloquear tiene la IA apagada, asi que el atacante tiene
    # que llegar hasta el con mas toques
    for _ in range(8 if block else 12):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    held = button.split("+")
    lines += ["[[actions]]", "player = 1", f"at = {normal_at}", "frames = 4",
              "buttons = [" + ", ".join(f'"{b}"' for b in held) + "]", ""]
    return "\n".join(lines)


def first_accumulators(out: Path) -> dict:
    events = out / "uni-probe" / "events.ndjson"
    result = {}
    if not events.exists():
        return result
    for line in events.open():
        if '"combat_accumulator_write"' not in line:
            continue
        e = json.loads(line)
        ctx = e.get("formula_context") or {}
        if ctx.get("mode") is None:
            continue
        field = e.get("field")
        if field in result:
            continue
        value = e.get("value")
        result[field] = value - 65536 if value > 32767 else value
    return result


def run_case(attacker: str, defender: str, button: str, block: bool,
             out_root: Path, normal_at: int = 76, approach: int = 45) -> dict:
    sc = out_root / f"s-{attacker}-{int(block)}.toml"
    sc.write_text(scenario(attacker, defender, button, block, normal_at, 200,
                           approach))
    out = out_root / f"r-{attacker}-{int(block)}"
    if out.exists():
        shutil.rmtree(out)
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    uni = ROOT / "fs_extracted" / UNI.get(attacker, "0044_0014.UNI")
    proc = subprocess.run([sys.executable, str(RUNNER), "--headless",
                           "--scenario", str(sc),
                           "--uni-probe", str(uni), "--uni-first", "0",
                           "--uni-last", "199", "--out", str(out)],
                          cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        return {}
    return first_accumulators(out)


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--attackers", default="ralf,kula,shen-woo,kyo,ash")
    ap.add_argument("--approach", type=int, default=45)
    ap.add_argument("--normal", type=int, default=76,
                    help="frame de pelea del golpe")
    ap.add_argument("--acc", type=int, default=0,
                    help="accion a forzar (0 = la que salga)")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="hp")
    ap.add_argument("--out-root", type=Path, default=Path("/tmp/opencode/bsweep"))
    args = ap.parse_args()
    args.out_root.mkdir(parents=True, exist_ok=True)
    print(f"{'atacante':>10} | {'bloq dmg':>8} {'bloq stun':>9} | "
          f"{'libre dmg':>9} {'libre stun':>10} | {'blockstun':>9}")
    for attacker in args.attackers.split(","):
        attacker = attacker.strip()
        if not attacker:
            continue
        b = run_case(attacker, args.defender, args.button, True, args.out_root, args.normal, args.approach)
        h = run_case(attacker, args.defender, args.button, False, args.out_root, args.normal, args.approach)
        if not b or not h:
            print(f"{attacker:>10} | (sin captura)")
            continue
        bd, bs = b.get("health"), b.get("stun")
        hd, hs = h.get("health"), h.get("stun")
        bstun = (abs(hs) - abs(bs)) if (bs is not None and hs is not None) else None
        print(f"{attacker:>10} | {str(bd):>8} {str(bs):>9} | {str(hd):>9} {str(hs):>10} | "
              f"{str(bstun):>9}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
