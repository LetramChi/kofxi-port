#!/usr/bin/env python3
"""Comprueba que el registro de daño vive en el hitbox del atacante.

En runtime, el hitbox que conecta lleva el **registro de daño** en su byte
+6 (la estructura de caja que el guest pasa a la callback de colisión).  Este
script correlaciona, en las corridas del arnés:

- el evento `combat_accumulator_write` (que publica el `parameter_index` = el
  registro que el guest usó para ese golpe), y
- el evento `collision_callback_args` (que publica los 10 bytes del hitbox
  atacante, `box1`).

Si el byte +6 del hitbox coincide con el registro en todos los golpes, la
regla es **por hitbox** y no por acción, que es lo que el visor necesita.

    python3 scripts/verify_hitbox_record.py --root /tmp/opencode/action_map2
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path


def load_events(path: Path) -> list[dict]:
    rows = []
    if not path.exists():
        return rows
    with path.open() as handle:
        for line in handle:
            try:
                rows.append(json.loads(line))
            except json.JSONDecodeError:
                continue
    return rows


def hits_and_boxes(rows: list[dict], window: int = 3):
    """(frame, registro, byte+6 del hitbox atacante) de cada golpe."""
    records: dict[int, int] = {}
    for row in rows:
        if row.get("kind") != "combat_accumulator_write" or row.get("field") != "health":
            continue
        context = row.get("formula_context") or {}
        index = context.get("parameter_index")
        if index is not None:
            records.setdefault(row["frame"], index)
    boxes: dict[int, list[int]] = {}
    for row in rows:
        if row.get("kind") != "collision_callback_args":
            continue
        raw = row.get("box1_bytes") or ""
        if len(raw) < 14:
            continue
        boxes.setdefault(row["frame"], []).append(int(raw[12:14], 16))
    out = []
    for frame, record in sorted(records.items()):
        for offset in range(-window, window + 1):
            for value in boxes.get(frame + offset, []):
                out.append((frame, record, value, offset))
                break
            else:
                continue
            break
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True,
                        help="directorio con <personaje>/run/uni-probe/events.ndjson")
    args = parser.parse_args()
    total = agree = 0
    for character in sorted(p for p in args.root.iterdir() if p.is_dir()):
        events = load_events(character / "run" / "uni-probe" / "events.ndjson")
        if not events:
            continue
        for frame, record, byte6, offset in hits_and_boxes(events):
            total += 1
            ok = byte6 == record
            agree += ok
            flag = "" if ok else "   <-- NO COINCIDE"
            print(f"{character.name:12s} frame {frame:6d}: registro {record:3d}  "
                  f"hitbox byte+6 = {byte6:3d}{flag}")
    print(f"\ngolpes: {total}  coincidencias: {agree}")
    return 0 if total and agree == total else 1


if __name__ == "__main__":
    raise SystemExit(main())
