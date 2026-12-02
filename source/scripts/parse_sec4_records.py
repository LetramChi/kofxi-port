#!/usr/bin/env python3
"""Parsea los scripts del Sec4 y saca el registro de daño que fija el A01C.

El opcode **A01C** del script deja el registro de daño en `object + 0x442`
(es el `uni_script_a01c` del código C: escribe el primer operando, el segundo
y un tercero escalado, y enciende un flag).  Por eso hay dos fuentes del
registro:

- si el script de la acción **tiene un A01C**, el registro es su primer
  operando;
- si no lo tiene, el registro es el **byte 0 de la caja de ataque** del
  Sec10 (medido en runtime).

El parseo necesita saber cuántos operandos consume cada opcode: eso está en
`data/sec4_operand_counts.json` (los handlers transcritos en C y el
desensamblado del ejecutable).  La comprobación fuerte del parseo es que
**consume exactamente la entrada**: si no, el opcode es desconocido y la
entrada se marca como no parseada.

    python3 scripts/parse_sec4_records.py --character ash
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

from src.pal_uni_parser import UNIFile  # noqa: E402
from uni_combat_tables import NAME_TO_ID, UNI_FILES  # noqa: E402
from webapp.kofxi_web.etl.extractors import parse_sec5_dispatch  # noqa: E402

COUNTS_PATH = ROOT / "data/sec4_operand_counts.json"
A01C = 0x01C


def load_counts() -> dict[str, int]:
    data = json.loads(COUNTS_PATH.read_text())
    return data["counts"]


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


def parse_entry(raw: bytes, counts: dict[str, int]) -> tuple[list[tuple[int, int]], bool]:
    """(opcode, primer operando) de cada instrucción y si la entrada se
    consumió entera."""
    out: list[tuple[int, int]] = []
    position = 0
    while position + 2 <= len(raw):
        opcode = struct.unpack_from("<H", raw, position)[0]
        if opcode == 0xFFFF:
            return out, position + 2 == len(raw)
        if (opcode & 0xF000) != 0xA000:
            return out, False
        key = f"0x{opcode & 0xFFF:03X}"
        count = counts.get(key)
        if count is None:
            return out, False
        position += 2
        first = struct.unpack_from("<H", raw, position)[0] if count and position + 2 <= len(raw) else None
        out.append((opcode & 0xFFF, first if first is not None else 0))
        position += count * 2
    return out, position == len(raw)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--character", default="ash")
    args = parser.parse_args()
    counts = load_counts()
    path = ROOT / "fs_extracted" / UNI_FILES[NAME_TO_ID[args.character]]
    uni = UNIFile.parse(path.read_bytes())
    entries = sec4_entries(uni)
    dispatch = parse_sec5_dispatch(uni.sections[5].data)
    by_entry: dict[int, list[int]] = {}
    for action, (entry, _type, _slot) in enumerate(dispatch):
        by_entry.setdefault(entry, []).append(action)
    ok = bad = 0
    with_a01c = 0
    for index, raw in enumerate(entries):
        instructions, complete = parse_entry(raw, counts)
        if complete:
            ok += 1
        else:
            bad += 1
        records = [operand for opcode, operand in instructions if opcode == A01C]
        if records:
            with_a01c += 1
            if index in by_entry:
                print(f"  entrada {index:4d}: A01C -> registro {records[0]:3d} "
                      f"(acciones {by_entry[index][:6]})")
    print(f"\nentradas: {len(entries)}  parseadas enteras: {ok}  incompletas: {bad}  "
          f"con A01C: {with_a01c}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
