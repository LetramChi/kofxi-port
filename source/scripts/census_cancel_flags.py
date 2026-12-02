#!/usr/bin/env python3
"""Censo de los flags por frame de las acciones (ventanas de cancelacion).

Cada registro de Sec10 lleva en su cuerpo los bytes que el motor escribe en el
estado del actor (`state+0x16`..`state+0x1F`): el byte `state+0x18/0x19` es el
`flags2` del parser, y el motor lo usa para las puertas de cancelacion
(`uni.c`: `R8(state + 0x19u) & 2u` mueve los bits de `object+0x49C/+0x498`).

Este script lista, por personaje y accion, cuantos frames llevan cada bit de
`state+0x18` y de `state+0x19`, para contrastar con las ventanas medidas en
runtime (`scripts/measure_cancel_window.py`).

Uso:
    python3 scripts/census_cancel_flags.py fs_extracted
    python3 scripts/census_cancel_flags.py fs_extracted --normal 88 99
"""
from __future__ import annotations

import argparse
import collections
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def census(source: Path, only: set[int] | None) -> list[dict]:
    rows = []
    for path in sorted(source.glob("*.UNI")):
        sidecar = ROOT / "docs/research/uni-mapped" / f"{path.name}.mapped.json"
        if not sidecar.exists():
            continue
        side = json.loads(sidecar.read_text())
        actions = side.get("maps", {}).get("action_dispatch", {}).get("actions")
        if not actions:
            continue
        uni = UNIFile.parse(path.read_bytes())
        anims = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
        for action in actions:
            action_id = action["action_id"]
            if only and action_id not in only:
                continue
            records = []
            for anim_id in action.get("anim_ids") or []:
                anim = anims.get(anim_id)
                if anim:
                    records.extend(anim.records)
            if not records:
                continue
            low = collections.Counter()
            high = collections.Counter()
            for record in records:
                for bit in range(8):
                    if record.flags2 & (1 << bit):
                        low[bit] += 1
                    if (record.flags2 >> 8) & (1 << bit):
                        high[bit] += 1
            # El byte `state` del registro dice si el ataque es agachado (1) o
            # de pie (0).  No todos los personajes comparten el orden de ids:
            # Gato, por ejemplo, tiene los normales agachados en otras acciones.
            states = collections.Counter(record.state for record in records)
            rows.append({
                "character": side["character"].get("name"),
                "action_id": action_id,
                "state": states.most_common(1)[0][0],
                "records": len(records),
                "frames": sum(record.duration for record in records),
                "state18_bits": {b: low[b] for b in sorted(low)},
                "state19_bits": {b: high[b] for b in sorted(high)},
                "hitbox_active_frames": sum(1 for r in records if r.hitbox_active & 0x0F),
                "attack_box_frames": sum(1 for r in records if r.hitbox_mask & 0x01),
            })
    return rows


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, nargs="?", default=ROOT / "fs_extracted")
    parser.add_argument("--normal", type=int, action="append",
                        help="restringe a estas acciones (repetible)")
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    rows = census(args.source, set(args.normal) if args.normal else None)
    for row in rows:
        print(f"{row['character']:20} acc {row['action_id']:4} state {row['state']} frames {row['records']:3} "
              f"({row['frames']:3} ticks)  state18 {row['state18_bits']}  "
              f"state19 {row['state19_bits']}  caja-ofensiva {row['attack_box_frames']} "
              f"activa {row['hitbox_active_frames']}")
    if args.json:
        args.json.write_text(json.dumps(rows, indent=2) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
