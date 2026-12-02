#!/usr/bin/env python3
"""Censo real de opcodes del Sec4 (qué se usa de verdad) y trabajo de F4.

El censo de F2 (`f2-sec4-handler-inventory-2026-10-08.md`) es **estructural**:
cuenta las palabras A0xx que aparecen en los scripts, sin saber cuales son
operandos y cuales opcodes.  Con la tabla de operandos por opcode
(`data/sec4_operand_counts.json`) el script se parsea entero, y entonces si se
puede contar el uso real: que opcode ejecuta cada accion.

De aqui sale la lista de trabajo de F4: los opcodes que se usan y que siguen
en el guest (sin implementacion C en `uni_sec4_dispatch`).

    python3 scripts/sec4_opcode_census.py --out docs/research/runtime/sec4-opcode-census-2026-10-22.json
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "scripts"))

from src.pal_uni_parser import UNIFile  # noqa: E402
from uni_combat_tables import NAME_TO_ID, UNI_FILES  # noqa: E402
from webapp.kofxi_web.etl.extractors import parse_sec5_dispatch  # noqa: E402

COUNTS_PATH = ROOT / "data/sec4_operand_counts.json"

# Los opcodes con implementacion C en decomp/kofxi/src/uni.c (uni_sec4_dispatch).
LIFTED = {
    0x000: "uni_script_a000", 0x001: "uni_script_a001", 0x002: "uni_script_a002",
    0x003: "uni_script_a003", 0x010: "uni_script_a010", 0x015: "uni_script_a015",
    0x01A: "uni_script_a01a", 0x01B: "uni_script_a01b", 0x01C: "uni_script_a01c",
    0x024: "uni_script_a024", 0x028: "uni_script_a028", 0x029: "uni_script_a029",
    0x02C: "uni_script_a02c", 0x05C: "uni_script_a05c", 0x06A: "uni_script_a06a",
    0x06B: "uni_script_a06b", 0x080: "uni_script_a080",
    0x006: "uni_script_a006",
}


def sec4_entries(uni) -> list[bytes]:
    s4 = uni.sections[4].data
    count = struct.unpack_from("<H", s4, 0)[0]
    base = 2 + count * 2
    offsets = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
    return [s4[offsets[i]:(offsets[i + 1] if i + 1 < count else len(s4))]
            for i in range(count)]


def parse_entry(raw: bytes, counts: dict[str, int]):
    """(opcodes de la entrada, si la entrada se consumio entera)."""
    out = []
    position = 0
    while position + 2 <= len(raw):
        opcode = struct.unpack_from("<H", raw, position)[0]
        if opcode == 0xFFFF or (opcode & 0xF000) != 0xA000:
            return out, False
        count = counts.get(f"0x{opcode & 0xFFF:03X}")
        if count is None:
            return out, False
        out.append(opcode & 0xFFF)
        position += 2 + count * 2
    return out, position == len(raw)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    counts = json.loads(COUNTS_PATH.read_text())["counts"]
    usage: Counter = Counter()
    characters: dict[str, set] = defaultdict(set)
    actions: dict[str, list[int]] = defaultdict(list)
    entries_total = entries_parsed = 0
    for name, fname in zip(NAME_TO_ID, UNI_FILES):
        path = ROOT / "fs_extracted" / fname
        if not path.exists():
            continue
        uni = UNIFile.parse(path.read_bytes())
        entries = sec4_entries(uni)
        dispatch = parse_sec5_dispatch(uni.sections[5].data)
        for action, (entry, _type, _slot) in enumerate(dispatch):
            if entry >= len(entries):
                continue
            opcodes, complete = parse_entry(entries[entry], counts)
            entries_total += 1
            if complete:
                entries_parsed += 1
            for opcode in opcodes:
                usage[opcode] += 1
                characters[f"0x{opcode:03X}"].add(name)
                actions[f"0x{opcode:03X}"].append(action)
    print(f"entradas de accion: {entries_total}  parseadas enteras: {entries_parsed}")
    print(f"opcodes usados: {len(usage)}")
    print("\nuso real por opcode (acciones que lo ejecutan):")
    print(f"  {'opcode':8s} {'usado en':>8s}  {'personajes':>10s}  C")
    for opcode, times in usage.most_common():
        key = f"0x{opcode:03X}"
        c = LIFTED.get(opcode, "-")
        print(f"  A{opcode:03X}  {times:>8d}  {len(characters[key]):>10d}  {c}")
    sin_c = [op for op in usage if op not in LIFTED]
    print(f"\nSIN implementacion C y en uso: {len(sin_c)} -> "
          + ", ".join(f"A{op:03X}" for op in sorted(sin_c, key=lambda o: -usage[o])))
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps({
            "entries_total": entries_total,
            "entries_parsed": entries_parsed,
            "usage": {f"0x{op:03X}": {
                "actions": times,
                "characters": sorted(characters[f"0x{op:03X}"]),
                "lifted": LIFTED.get(op, ""),
            } for op, times in usage.items()},
        }, indent=1, sort_keys=True) + "\n")
        print(f"\n-> {args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
