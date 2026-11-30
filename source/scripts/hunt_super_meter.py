#!/usr/bin/env python3
"""Caza del medidor de super (barra) en la RAM del recom.

El medidor no es la vida, ni el stun, ni la guardia: es un valor **por
personaje** que sube cuando conectan golpes (o los bloquean) y que se gasta
con un super. Este script monta varios escenarios, captura la RAM al final de
cada uno y busca los campos cuyo comportamiento se parezca a un medidor:

- que **no** cambien con el personaje parado (el idle no da barra);
- que **suban** cuando un normal conecta;
- que **bajen** al gastar un super;
- que suban al **oponente** cuando el otro hace el taunt (acción 270, botón
  `start`).

No decide cuál es el medidor: propone candidatos y explica por qué. La
confirmación final es visual (el HUD) o el código del guest que lo escribe.

    python3 scripts/hunt_super_meter.py --out-root /tmp/opencode/meter
"""
from __future__ import annotations

import json
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = 0x8C000000
# El actor mide 0x600 bytes; los bloques de equipo 0x1F8.
ACTOR_SPAN = 0x600


def scenario(attacker: str, defender: str, kind: str) -> str:
    lines = ["version = 1", "seed = 1", "duration_frames = 200",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{attacker}", "terry", "shen-woo"]',
             'order = "ABC"', "leader = 1", "",
             "[p2]", f'team = ["{defender}", "gato", "ryo"]',
             'order = "ABC"', "leader = 1", ""]
    walk = []
    at = 55
    for _ in range(7):
        walk.append(["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                     'buttons = ["right"]', ""])
        at += 2
    if kind == "idle":
        pass
    elif kind == "hit":
        walk.append(["[[actions]]", "player = 1", f"at = {at}", "frames = 4",
                     'buttons = ["hp"]', ""])
    elif kind == "blocked":
        # el defensor mantiene la espalda y el atacante golpea cerca
        lines += ["[[actions]]", "player = 2", "at = 60", "frames = 24",
                  'buttons = ["right"]', ""]
        walk.append(["[[actions]]", "player = 1", f"at = {at}", "frames = 4",
                     'buttons = ["lp"]', ""])
    elif kind == "super":
        walk += [["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["down"]', ""],
                 ["[[actions]]", "player = 1", f"at = {at + 2}", "frames = 2",
                  'buttons = ["down", "right"]', ""],
                 ["[[actions]]", "player = 1", f"at = {at + 4}", "frames = 2",
                  'buttons = ["right"]', ""],
                 ["[[actions]]", "player = 1", f"at = {at + 6}", "frames = 4",
                  'buttons = ["hp"]', ""]]
    elif kind == "taunt_p1":
        walk.append(["[[actions]]", "player = 1", "at = 70", "frames = 6",
                     'buttons = ["start"]', ""])
    elif kind == "taunt_p2":
        walk.append(["[[actions]]", "player = 2", "at = 70", "frames = 6",
                     'buttons = ["start"]', ""])
    else:
        raise ValueError(kind)
    lines += [s for w in walk for s in w]
    lines += ["[[captures]]", "at = 150", 'label = "fin"']
    return "\n".join(lines)


def run(kind: str, out_root: Path) -> tuple[bytes, dict[int, int]] | None:
    out = out_root / kind
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "scenario.toml").write_text(scenario("ralf", "oswald", kind))
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(out / "scenario.toml"),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "199", "--out", str(out / "run")],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        print(f"{kind}: la ejecución falló", file=sys.stderr)
        return None
    run_dir = out / "run"
    captures = sorted(run_dir.glob("capture-*.ram"))
    if not captures:
        print(f"{kind}: sin captura", file=sys.stderr)
        return None
    ram = captures[-1].read_bytes()
    # la captura son 16 MiB: se borra en cuanto se ha ledo
    for capture in captures:
        capture.unlink()
    actors: dict[int, int] = {}
    for line in (run_dir / "events.ndjson").open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") == "sample":
            for player in event["players"]:
                actors[player["player"]] = player["object"]
            break
    return ram, actors


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/meter"))
    args = ap.parse_args()
    kinds = ("idle", "hit", "blocked", "super", "taunt_p1", "taunt_p2")
    data = {}
    for kind in kinds:
        result = run(kind, args.out_root)
        if result is None:
            continue
        data[kind] = result
        print(f"{kind:9s} ok")
    if "idle" not in data:
        return 1
    # Se guarda lo que hace falta para analizarlo sin la RAM entera.
    dump = {}
    for kind, (ram, act) in data.items():
        dump[kind] = {str(pl): ram[obj - BASE:obj - BASE + ACTOR_SPAN].hex()
                      for pl, obj in act.items()}
    (args.out_root / "actors.json").write_text(json.dumps(dump))
    idle, actors = data["idle"]

    def u16(ram: bytes, addr: int) -> int:
        return struct.unpack_from("<H", ram, addr - BASE)[0]

    def u8(ram: bytes, addr: int) -> int:
        return ram[addr - BASE]

    # ¿cambió algo con el taunt en el oponente?
    print("\n=== el taunt (accion 270) en el oponente ===")
    for kind in ("taunt_p1", "taunt_p2"):
        if kind not in data:
            continue
        ram, act = data[kind]
        quien = 1 if kind == "taunt_p2" else 2
        obj = act[quien]
        camb = [(i, u8(idle, obj + i), u8(ram, obj + i))
                for i in range(ACTOR_SPAN) if u8(idle, obj + i) != u8(ram, obj + i)]
        print(f"  {kind}: el oponente (P{quien}) cambia {len(camb)} bytes del actor")
        for i, a, b in camb[:24]:
            print(f"     actor+0x{i:03X}: {a} -> {b}")

    print("\n=== candidatos: suben al golpe y no con el idle ===")
    rows = []
    for pl, obj in actors.items():
        for i in range(ACTOR_SPAN):
            v_idle = u8(idle, obj + i)
            if v_idle != 0:
                continue
            v_hit = u8(data["hit"][0], obj + i) if "hit" in data else 0
            v_block = u8(data["blocked"][0], obj + i) if "blocked" in data else 0
            v_super = u8(data["super"][0], obj + i) if "super" in data else 0
            if v_hit > 0 and v_hit <= 1000:
                rows.append((pl, i, v_idle, v_hit, v_block, v_super))
    for pl, i, v_idle, v_hit, v_block, v_super in rows[:40]:
        print(f"  P{pl} actor+0x{i:03X}: idle={v_idle} golpe={v_hit} "
              f"bloqueo={v_block} super={v_super}")
    if not rows:
        print("  (ningún campo del actor que empiece en 0 y crezca con el golpe)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
