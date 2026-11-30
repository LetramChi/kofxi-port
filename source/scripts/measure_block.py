#!/usr/bin/env python3
"""Mide un bloqueo: el golpe que el defensor aguanta con la guardia puesta.

La receta (medida el 21-oct-2026, con el recom):

- el **atacante** camina hacia el defensor hasta ponerse a distancia de un
  normal cercano;
- el **defensor** mantiene `right` (su espalda) en una ventana que cubre el
  contacto.  Ojo: `right` es "atrás" **para el jugador 2**, que está a la
  derecha de la pantalla; para el jugador 1 sería `left`;
- el atacante golpea con un normal.

El resultado del bloqueo es: **sin daño, sin stun**, y el **medidor de
guardia baja** (112 -> 109 en el caso medido).  El defensor entra en la
**acción 39** (guardia de pie) y luego en 41 (empuje) y 40.

    python3 scripts/measure_block.py --attacker ash --defender oswald
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# La accion 39 es la guardia de pie; 41 el empuje y 40 la salida.
GUARD_ACTIONS = (39, 40, 41, 42)


def scenario(attacker: str, defender: str, button: str, taps: int,
             hold_start: int, hold_frames: int, attack_at: int,
             duration: int = 240) -> str:
    roster = ["ash", "oswald", "gato", "ryo", "terry", "shen-woo"]
    backups = [name for name in roster if name not in (attacker, defender)][:2]
    team1 = [attacker, *backups]
    team2 = [defender, *[n for n in roster if n not in (attacker, defender, *backups)][:2]]
    lines = ["version = 1", "seed = 1", f"duration_frames = {duration}",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{team1[0]}", "{team1[1]}", "{team1[2]}"]',
             'order = "ABC"', "leader = 1", "",
             "[p2]", f'team = ["{team2[0]}", "{team2[1]}", "{team2[2]}"]',
             'order = "ABC"', "leader = 1", ""]
    # El defensor mantiene la espalda: para el jugador 2 (derecha) es `right`.
    lines += ["[[actions]]", "player = 2", f"at = {hold_start}",
              f"frames = {hold_frames}", 'buttons = ["right"]', ""]
    at = 55
    for _ in range(taps):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    lines += ["[[actions]]", "player = 1", f"at = {attack_at}", "frames = 4",
              f'buttons = ["{button}"]', ""]
    return "\n".join(lines)


def run(attacker: str, defender: str, button: str, taps: int, hold_start: int,
        hold_frames: int, attack_at: int, out_root: Path) -> dict | None:
    out = out_root / f"{attacker}_{defender}_{button}"
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "scenario.toml").write_text(
        scenario(attacker, defender, button, taps, hold_start, hold_frames, attack_at))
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
    actions: list[tuple] = []
    for line in (run_dir / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") != "sample":
            continue
        for player in event["players"]:
            actions.append((event["frame"], player["player"], player["actionID"],
                            player["x"], player["health"], player["stun"],
                            player["guard"]))
    accumulators: list[tuple] = []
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
            accumulators.append((event["frame"], event["field"],
                                 value - 65536 if value > 32767 else value))
    damage = [line for line in (run_dir / "stderr.txt").read_text().splitlines()
              if "kofxi damage trace" in line]
    attack_action = None
    for frame, field, value in accumulators:
        if field != "guard":
            continue
        earlier = [a for a in actions if a[1] == 1 and a[0] <= frame + 1]
        if earlier:
            attack_action = max(earlier, key=lambda a: a[0])[2]
        break
    return {"actions": actions, "accumulators": accumulators, "damage": damage,
            "attack_action": attack_action}


def predict_guard_cost(attacker: str, defender: str, data: dict) -> int | None:
    """El coste de guardia previsto por el UNI.

    trunc( campo 0x09 del ataque * campo 0x04 del receptor / 100 )
    Ver docs/research/runtime/block-medido-2026-10-21.md.
    """
    action = data.get("attack_action")
    if action is None:
        return None
    import sys as _sys
    _sys.path.insert(0, str(ROOT / "src"))
    _sys.path.insert(0, str(ROOT / "scripts"))
    from pal_uni_parser import UNIFile, damage_record_table, param_records
    from uni_combat_tables import NAME_TO_ID, UNI_FILES

    def field(character: str, record: int, index: int) -> int | None:
        """El byte `index` del registro `record` de la tabla de acciones."""
        uni = UNIFile.parse(
            (Path("fs_extracted") / UNI_FILES[NAME_TO_ID[character]]).read_bytes())
        records = param_records(uni)
        if record * 18 + index >= len(records):
            return None
        return records[record * 18 + index]

    def receiver_field(character: str, index: int) -> int | None:
        """El byte `index` de la **Sec3 secuencia 1** del receptor.

        Es el registro 1 de su tabla de parametros (el que lee el dano):
        no es el registro 1 de la secuencia 0, que son las acciones.
        """
        import struct
        uni = UNIFile.parse(
            (Path("fs_extracted") / UNI_FILES[NAME_TO_ID[character]]).read_bytes())
        section3 = uni.sections[3].data
        offsets = []
        pos = 0
        while pos + 2 <= len(section3):
            value = struct.unpack_from("<H", section3, pos)[0]
            if value == 0xFFFF:
                break
            offsets.append(value)
            pos += 2
        if len(offsets) < 2:
            return None
        base = offsets[1]
        if base + index >= len(section3):
            return None
        return section3[base + index]

    uni = UNIFile.parse(
        (Path("fs_extracted") / UNI_FILES[NAME_TO_ID[attacker]]).read_bytes())
    table = damage_record_table(uni)
    if action >= len(table):
        return None
    attack = field(attacker, table[action], 8)          # campo 0x09 = byte 8
    receiver = receiver_field(defender, 5)                 # campo 0x04 = byte 5
    if attack is None or receiver is None:
        return None
    return int(attack * receiver / 100)


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--attacker", default="ash")
    ap.add_argument("--defender", default="oswald")
    ap.add_argument("--button", default="lp")
    ap.add_argument("--taps", type=int, default=21, help="pasos de aproximación")
    ap.add_argument("--hold-start", type=int, default=94)
    ap.add_argument("--hold-frames", type=int, default=16)
    ap.add_argument("--attack-at", type=int, default=100)
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/measure_block"))
    args = ap.parse_args()

    data = run(args.attacker, args.defender, args.button, args.taps,
               args.hold_start, args.hold_frames, args.attack_at, args.out_root)
    if data is None:
        print("la ejecución falló")
        return 1

    print(f"{args.attacker} contra {args.defender} (botón {args.button})")
    print("--- secuencia del defensor ---")
    previous = None
    for frame, player, action, x, health, stun, guard in data["actions"]:
        if player != 2:
            continue
        state = (action, health, stun, guard)
        if state == previous:
            continue
        previous = state
        tag = "  <- guardia" if action in GUARD_ACTIONS else ""
        print(f"   f{frame:5d} act={action:4d} x={x:4d} vida={health} "
              f"stun={stun} guardia={guard}{tag}")
    print("--- acumuladores que escribe el guest ---")
    for frame, field, value in data["accumulators"]:
        if value == 0:
            continue
        print(f"   f{frame:5d} {field:7s} {value:+d}")
    for line in data["damage"]:
        print("   ", line.split("kofxi damage trace: ")[-1])
    prediction = predict_guard_cost(args.attacker, args.defender, data)
    if prediction is not None:
        measured = next((value for _, field, value in data["accumulators"]
                         if field == "guard"), None)
        print(f"   coste de guardia previsto: {prediction}  medido: {measured}  "
              f"{'OK' if measured is not None and abs(measured) == prediction else 'DIFIERE'}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
