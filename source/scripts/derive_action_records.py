#!/usr/bin/env python3
"""Deriva el registro de daño de cada acción (Sec4 + Sec10).

El registro de daño tiene **dos fuentes** y son complementarias:

- si el script del Sec4 de la acción lleva el opcode **A01C**, el registro es
  su primer operando (el A01C lo escribe en `object + 0x442` sin condiciones:
  `uni_script_a01c` en decomp/kofxi/src/uni.c);
- si el script **no** lleva A01C, el registro es el **byte 0 de la caja de
  ataque** del Sec10 (medido en runtime: el byte +6 de la caja que el guest
  pasa a la callback de colisión es el registro que aplicó).

Las dos fuentes no se solapan: las acciones con A01C son precisamente las
que no tienen un byte 0 de caja de ataque que sea un registro válido.

    python3 scripts/derive_action_records.py --pairs docs/research/runtime/action-record-map-2026-10-22.json
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "scripts"))

from src.pal_uni_parser import (  # noqa: E402
    UNIFile, parse_animation_table, param_records, PARAM_RECORD_SIZE,
)
from uni_combat_tables import NAME_TO_ID, UNI_FILES  # noqa: E402
from webapp.kofxi_web.etl.extractors import parse_sec4_animids, parse_sec5_dispatch  # noqa: E402

COUNTS_PATH = ROOT / "data/sec4_operand_counts.json"
NO_DAMAGE_BOX = 63
A01C = 0x01C


def load_counts() -> dict[str, int]:
    return json.loads(COUNTS_PATH.read_text())["counts"]


def sec4_entries(uni) -> list[bytes]:
    s4 = uni.sections[4].data
    count = struct.unpack_from("<H", s4, 0)[0]
    base = 2 + count * 2
    offsets = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
    out = []
    for index in range(count):
        end = offsets[index + 1] if index + 1 < count else len(s4)
        out.append(s4[offsets[index]:end])
    return out


def entry_a01c(raw: bytes, counts: dict[str, int]) -> int | None:
    """El operando del A01C de una entrada del Sec4 (o None)."""
    position = 0
    while position + 2 <= len(raw):
        opcode = struct.unpack_from("<H", raw, position)[0]
        if opcode == 0xFFFF or (opcode & 0xF000) != 0xA000:
            return None
        count = counts.get(f"0x{opcode & 0xFFF:03X}")
        if count is None:
            return None
        position += 2
        if (opcode & 0xFFF) == A01C:
            if count and position + 2 <= len(raw):
                return struct.unpack_from("<H", raw, position)[0]
            return None
        position += count * 2
    return None


def hitbox_records(uni) -> dict[int, list[int]]:
    """acción -> los registros que le pueden tocar por hitbox."""
    dispatch = parse_sec5_dispatch(uni.sections[5].data)
    entry_anims = parse_sec4_animids(uni.sections[4].data)
    anims = {a.anim_id: a for a in parse_animation_table(uni.sections[10].data)}
    out: dict[int, list[int]] = {}
    for action, (entry, _type, _slot) in enumerate(dispatch):
        values: set[int] = set()
        for anim_id in (entry_anims[entry] if entry < len(entry_anims) else []):
            anim = anims.get(anim_id)
            if anim is None:
                continue
            for record in anim.records:
                if not record.hitbox_mask & 0x01:
                    continue
                for box in record.hitboxes:
                    if box.slot == 0 and box.visual_param != NO_DAMAGE_BOX:
                        values.add(box.visual_param)
        if values:
            out[action] = sorted(values)
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pairs", type=Path)
    parser.add_argument("--character")
    args = parser.parse_args()
    counts = load_counts()
    names = [args.character] if args.character else list(NAME_TO_ID)
    measured: dict[str, dict[str, list[int]]] = {}
    if args.pairs and args.pairs.exists():
        measured = json.loads(args.pairs.read_text())
    stats = {"a01c": 0, "hitbox": 0, "both": 0, "none": 0, "disagree": 0}
    checked = ok = 0
    for name in names:
        path = ROOT / "fs_extracted" / UNI_FILES[NAME_TO_ID[name]]
        if not path.exists():
            continue
        uni = UNIFile.parse(path.read_bytes())
        records = param_records(uni)
        count = len(records) // PARAM_RECORD_SIZE
        entries = sec4_entries(uni)
        dispatch = parse_sec5_dispatch(uni.sections[5].data)
        boxes = hitbox_records(uni)
        for action, (entry, _type, _slot) in enumerate(dispatch):
            record = entry_a01c(entries[entry], counts) if entry < len(entries) else None
            candidates = [v for v in boxes.get(action, []) if v < count]
            unique_box = candidates[0] if len(candidates) == 1 else None
            # La caja manda: en las acciones donde A01C y caja discrepan, la
            # segunda tabla de la Sec17 coincide con la caja (444/444) y con
            # el A01C (0/444).  El A01C se calcula para poder contrastarlo.
            derived = unique_box if unique_box is not None else record
            if record is not None and unique_box is not None:
                stats["both"] += 1
                if record != unique_box:
                    stats["disagree"] += 1
            elif record is not None:
                stats["a01c"] += 1
            elif unique_box is not None:
                stats["hitbox"] += 1
            else:
                stats["none"] += 1
            if name in measured:
                for expected in measured[name].get(str(action), []):
                    checked += 1
                    if derived == expected:
                        ok += 1
                    else:
                        print(f"  {name} acción {action}: esperado {expected}, "
                              f"derivado {derived} (A01C={record}, hitbox={candidates})")
    print(f"\nacciones: A01C {stats['a01c']}  hitbox {stats['hitbox']}  "
          f"ambas {stats['both']}  (de las cuales discrepan: {stats['disagree']})  "
          f"ninguna {stats['none']}")
    print(f"pares medidos comprobados: {checked}  correctos: {ok}")
    return 0 if checked and ok == checked else 1


if __name__ == "__main__":
    raise SystemExit(main())
