#!/usr/bin/env python3
"""Mide la fórmula de daño del UNI y la contrasta con el dato estático.

El guest calcula el daño en `uni_combat_compute_damage_effect`
(`0x8C0A5378`), que se reimplementa en C y se sustituye en el recom. Con
`KOFXI_C_DAMAGE_TRACE=1` el guest imprime los componentes de cada golpe:

    base          = campo 0x02 (byte 3) del registro que usa la acción
    parameter_byte = byte 0 del registro 1 del receptor (su "campo 0x00")
    R             = término aleatorio del LCG global, en [-4, +4]

y el resultado es `trunc(base * (parameter_byte + R) / 100)`.

Este script lanza el escenario, lee la traza y añade la comprobación contra el
UNI (acción -> registro -> campo 2) para que la igualdad se pueda auditar.

    python3 scripts/measure_damage_formula.py --attacker ralf --defender oswald
"""
from __future__ import annotations

import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile, damage_record_table, param_records  # noqa: E402
from uni_combat_tables import NAME_TO_ID, UNI_FILES  # noqa: E402

RANDOM_MULTIPLIER = 0.000274658203125  # constante en 0x8C0A53EC

COMPONENTS = re.compile(
    r"kofxi damage components: base=(-?\d+) parameter_byte=(\d+) "
    r"receiver_scale_bits=(\d+) bucket_scale_bits=(\d+)")
TRACE = re.compile(
    r"kofxi damage trace: .*record_index=(\d+) category=(\d+) "
    r"rng_before=(\d+) rng_after=(\d+) effect=(-?\d+)")


def scenario(attacker: str, defender: str, button: str, hold: str | None,
             normal_at: int, duration: int, seed: int) -> str:
    """El atacante camina hacia el defensor y golpea; el defensor, si `hold`,
    mantiene una dirección (para el A/B)."""
    lines = ["version = 1", f"seed = {seed}", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{attacker}", "ash", "oswald"]', 'order = "ABC"',
             "leader = 1", "", "[p2]", f'team = ["{defender}", "gato", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    if hold:
        lines += ["[[actions]]", "player = 2", "at = 40", "frames = 140",
                  f'buttons = ["{hold}"]', ""]
    else:
        lines += ["[[cpu]]", "player = 2", "at = 30", ""]
    at = 55
    for _ in range(6):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    lines += ["[[actions]]", "player = 1", f"at = {normal_at}", "frames = 4",
              f'buttons = ["{button}"]', ""]
    return "\n".join(lines)


def run(attacker: str, defender: str, button: str, hold: str | None,
        normal_at: int, duration: int, seed: int, out_root: Path) -> Path | None:
    out_root.mkdir(parents=True, exist_ok=True)
    scenario_path = out_root / "scenario.toml"
    scenario_path.write_text(scenario(attacker, defender, button, hold,
                                      normal_at, duration, seed))
    out = out_root / "run"
    if out.exists():
        shutil.rmtree(out)
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    env["KOFXI_C_DAMAGE_TRACE"] = "1"
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(scenario_path),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "199", "--out", str(out)],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        print(f"{attacker} vs {defender}: la ejecución falló\n"
              f"{proc.stdout[-500:]}{proc.stderr[-500:]}", file=sys.stderr)
        return None
    return out


def tables(character: str) -> tuple[bytes, bytes]:
    uni = UNIFile.parse(
        (Path("fs_extracted") / UNI_FILES[NAME_TO_ID[character]]).read_bytes())
    return damage_record_table(uni), param_records(uni)


def attacker_action(out: Path) -> int | None:
    """Acción del atacante en el frame del golpe."""
    samples: dict[int, dict] = {}
    events = out / "events.ndjson"
    if events.exists():
        for line in events.open():
            try:
                event = json.loads(line)
            except json.JSONDecodeError:
                continue
            if event.get("kind") == "sample":
                samples[event["frame"]] = event
    hit_frame = None
    probe = out / "uni-probe" / "events.ndjson"
    if probe.exists():
        for line in probe.open():
            try:
                event = json.loads(line)
            except json.JSONDecodeError:
                continue
            if (event.get("kind") == "combat_accumulator_write"
                    and event.get("field") == "health"):
                hit_frame = event["frame"]
                break
    if hit_frame is None or not samples:
        return None
    earlier = [key for key in samples if key <= hit_frame + 2]
    if not earlier:
        return None
    return samples[max(earlier)]["players"][0]["actionID"]


def parse(out: Path) -> list[dict]:
    text = (out / "stderr.txt").read_text()
    rows = []
    for components, trace in zip(COMPONENTS.findall(text), TRACE.findall(text)):
        base, parameter_byte, receiver_bits, bucket_bits = (
            int(components[0]), int(components[1]),
            int(components[2]), int(components[3]))
        record_index = int(trace[0])
        rng_after = int(trace[3])
        effect = int(trace[4])
        random_value = (rng_after >> 16) & 0x7FFF
        random_term = int(random_value * RANDOM_MULTIPLIER) - 4
        raw = base * (parameter_byte + random_term) / 100.0
        rows.append({
            "base": base, "parameter_byte": parameter_byte,
            "receiver_scale": struct.unpack("<f", struct.pack("<I", receiver_bits))[0],
            "bucket_scale": struct.unpack("<f", struct.pack("<I", bucket_bits))[0],
            "record_index": record_index, "random_term": random_term,
            "raw": raw, "effect": effect,
        })
    return rows


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--attacker", default="ralf")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="hp")
    ap.add_argument("--hold", default=None,
                    help="dirección que mantiene el defensor (left/right)")
    ap.add_argument("--normal-at", type=int, default=76)
    ap.add_argument("--duration", type=int, default=200)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/damage_formula"))
    args = ap.parse_args()

    out = run(args.attacker, args.defender, args.button, args.hold,
              args.normal_at, args.duration, args.seed, args.out_root)
    if out is None:
        return 1
    rows = parse(out)
    if not rows:
        print("no hay golpes medidos")
        return 1
    action = attacker_action(out)
    table, records = tables(args.attacker)
    record = table[action] if action is not None and action < len(table) else None
    static_base = records[record * 18 + 3] if record is not None else None

    print(f"{args.attacker} (acción {action}) contra {args.defender}")
    print(f"{'registro':>8} {'base':>5} {'P':>4} {'R':>3} {'base*(P+R)/100':>15} "
          f"{'efecto':>7} {'scale':>6}")
    for row in rows:
        print(f"{row['record_index']:>8} {row['base']:>5} {row['parameter_byte']:>4} "
              f"{row['random_term']:>+3} {row['raw']:>15.4f} {row['effect']:>7} "
              f"{row['receiver_scale']:.2f}/{row['bucket_scale']:.2f}")
        predicted = int(row["raw"])
        measured = -row["effect"]     # el guest devuelve el efecto con signo negativo
        print(f"           predicho {predicted:+d}  medido {measured:+d}  "
              f"{'OK' if predicted == measured else 'DIFIERE'}")
    if static_base is not None:
        print(f"  UNI: damage_record_table[{action}] = {record}  campo 2 = {static_base}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
