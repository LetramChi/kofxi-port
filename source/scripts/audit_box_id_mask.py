#!/usr/bin/env python3
"""Audita el `box_id` de las cajas de Sec10 contra el empaquetado del runtime.

El runtime lee el id de las cajas 0-3 de un byte compartido con flags y lo
enmascara con `0x7F`; en las cajas 4-5 usa el byte entero
(`decomp/kofxi/src/uni.c:3968` y `:3986`).  Este script hace dos barridos:

1. Fichero: busca los bytes crudos de cada caja en el UNI y lista los ids con
   el bit 7 puesto, con su slot y su valor plegado; comprueba que el parser
   devuelve exactamente ese valor plegado en los slots 0-3.
2. Runtime: decodifica `hitbox_bytes` de las capturas (7 slots de 10 B, id en
   `+4`) y cuenta los ids >= 0x80 por slot.

Uso:
    python3 scripts/audit_box_id_mask.py
"""
from __future__ import annotations

import glob
import json
import re
import struct
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def descriptor_count(body: bytes) -> int:
    count = 1
    if body[8] & 0x10:
        count += 1
    if body[8] & 0x20:
        count += 1
    return count


def file_scan() -> tuple[Counter, list[tuple[str, int, int, int, int, int]]]:
    """Devuelve (conteo por slot, filas con id crudo >= 0x80)."""
    per_slot: Counter = Counter()
    rows = []
    for path in sorted((ROOT / "fs_extracted").glob("*.UNI")):
        section = UNIFile.parse(path.read_bytes()).sections[10].data
        for anim in parse_animation_table(section):
            for record in anim.records:
                body = section[record.offset + 2:record.offset + 12].ljust(
                    10, b"\x00")
                box_start = record.offset + 12 + 6 * descriptor_count(body) + 2
                parsed = {hb.slot: hb.box_id for hb in record.hitboxes}
                stored = 0
                for index in range(6):
                    if not body[6] & (1 << index):
                        continue
                    if box_start + 6 * stored + 6 > len(section):
                        stored += 1
                        continue
                    raw_id = section[box_start + 6 * stored + 1]
                    stored += 1
                    expected = raw_id & 0x7F if index < 4 else raw_id
                    if parsed.get(index) != expected:
                        raise SystemExit(
                            f"{path.name} anim {anim.anim_id} off "
                            f"{record.offset} slot {index}: parser "
                            f"{parsed.get(index)} != runtime {expected}")
                    if raw_id >= 0x80:
                        per_slot[index] += 1
                        rows.append((path.name, anim.anim_id, record.offset,
                                     index, raw_id, expected))
    return per_slot, rows


def runtime_scan() -> tuple[int, Counter, list[tuple[str, int, int]]]:
    """Devuelve (muestras, conteo de ids >= 0x80 por slot, ejemplos)."""
    samples = set()
    for path in glob.glob(str(ROOT / "docs/research/runtime/*.json")):
        text = Path(path).read_text()
        for match in re.finditer(r'"hitbox_bytes":\s*"([0-9a-fA-F]+)"', text):
            samples.add((path, match.group(1)))
    for path in glob.glob(str(ROOT / "artifacts/**/events.ndjson"),
                          recursive=True):
        for line in Path(path).read_text().splitlines():
            if "hitbox_bytes" not in line:
                continue
            event = json.loads(line)
            for player in event.get("players") or []:
                raw = player.get("hitbox_bytes")
                if raw:
                    samples.add((path, raw))
    per_slot: Counter = Counter()
    examples = []
    for path, raw in samples:
        data = bytes.fromhex(raw)
        for slot in range(7):
            box = data[slot * 10:(slot + 1) * 10]
            if len(box) == 10 and box[4] >= 0x80:
                per_slot[slot] += 1
                if len(examples) < 10:
                    examples.append((Path(path).name, slot, box.hex()))
    return len(samples), per_slot, examples


def main() -> int:
    per_slot, rows = file_scan()
    print(f"fichero: {len(rows)} cajas con id crudo >= 0x80, por slot: "
          f"{dict(sorted(per_slot.items()))}")
    for row in rows[:12]:
        print(f"  {row[0]} anim {row[1]} off {row[2]} slot {row[3]} "
              f"crudo 0x{row[4]:02X} -> 0x{row[5]:02X}")
    if len(rows) > 12:
        print(f"  ... ({len(rows) - 12} mas)")

    total, runtime_slots, examples = runtime_scan()
    print(f"\nruntime: {total} muestras de hitbox_bytes; ids >= 0x80 por "
          f"slot: {dict(sorted(runtime_slots.items()))}")
    for name, slot, box in examples:
        print(f"  {name} slot {slot}: {box}")
    print("\nslot 6 es la caja de colision (otro struct); un 0xFF en el slot 0 "
          "es un registro sin escribir.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
