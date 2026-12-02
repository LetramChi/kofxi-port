#!/usr/bin/env python3
"""Deriva el registro de daño de cada acción desde el Sec10 (por hitbox).

Medido en runtime: el **registro de daño vive en el byte 0 de la caja de
ataque** que conecta (el primer byte del hitbox en el Sec10).  Es decir, la
regla es **por hitbox**, no por acción: dos acciones distintas del mismo
personaje pueden usar registros distintos, y una misma acción puede tener
más de una caja con registros distintos (según el frame).

Este script contrasta esa regla con los pares medidos en runtime
(`scripts/measure_action_record_map.py --save`).

    python3 scripts/derive_hitbox_records.py \
        --pairs docs/research/runtime/action-record-map-2026-10-22.json
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "scripts"))

from src.pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402
from uni_combat_tables import NAME_TO_ID, UNI_FILES  # noqa: E402
from webapp.kofxi_web.etl.extractors import parse_sec4_animids, parse_sec5_dispatch  # noqa: E402


def hitbox_records(uni) -> dict[int, list[int]]:
    """acción -> la lista de registros (byte 0 de la caja de ataque) que le
    pueden tocar a esa acción, según las animaciones a las que apunta."""
    dispatch = parse_sec5_dispatch(uni.sections[5].data)
    entry_anims = parse_sec4_animids(uni.sections[4].data)
    anims = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
    out: dict[int, list[int]] = {}
    for action, (entry, _type, _slot) in enumerate(dispatch):
        values: list[int] = []
        for anim_id in (entry_anims[entry] if entry < len(entry_anims) else []):
            anim = anims.get(anim_id)
            if anim is None:
                continue
            for record in anim.records:
                # La caja de ataque es la del slot 0: el bit 0 de la máscara.
                if not record.hitbox_mask & 0x01:
                    continue
                for box in record.hitboxes:
                    if box.slot != 0:
                        continue
                    values.append(box.visual_param)
        if values:
            out[action] = sorted(set(values))
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pairs", type=Path, required=True,
                        help="JSON de scripts/measure_action_record_map.py --save")
    args = parser.parse_args()
    measured = json.loads(args.pairs.read_text())
    total = hit = ambiguous = missing = 0
    for name, pairs in sorted(measured.items()):
        path = ROOT / "fs_extracted" / UNI_FILES[NAME_TO_ID[name]]
        if not path.exists():
            print(f"{name:12s} sin UNI ({path.name})")
            continue
        uni = UNIFile.parse(path.read_bytes())
        derived = hitbox_records(uni)
        for action, records in sorted(pairs.items(), key=lambda kv: int(kv[0])):
            action = int(action)
            values = derived.get(action, [])
            for record in records:
                total += 1
                if not values:
                    missing += 1
                    print(f"{name:12s} acción {action:4d}: registro {record:3d}  "
                          f"SIN CAJA DE ATAQUE en el Sec10")
                elif record in values:
                    hit += 1
                    extra = "" if len(values) == 1 else f"  (candidatos: {values})"
                    print(f"{name:12s} acción {action:4d}: registro {record:3d}  OK{extra}")
                else:
                    hit += 0
                    print(f"{name:12s} acción {action:4d}: registro {record:3d}  "
                          f"NO ESTÁ entre {values}")
            if len(values) > 1:
                ambiguous += 1
    print(f"\npares: {total}  correctos: {hit}  sin caja: {missing}  "
          f"acciones con más de un candidato: {ambiguous}")
    return 0 if total and hit == total else 1


if __name__ == "__main__":
    raise SystemExit(main())
