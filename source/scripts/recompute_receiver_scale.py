#!/usr/bin/env python3
"""Reproduce en Python la ruta de escala por receptor del combate.

Es la lectura que hace `uni_combat_receiver_scale` (0x8C0A522C) en
`decomp/kofxi/src/uni.c`, sobre una imagen de RAM del runtime:

    class_index   = (receiver_selector & 0x0C) >> 2
    parameter_cls = read8(0x8C27CBABu + class_index * 0x1F8)
    if parameter_cls <= 2: scale = 1.0
    elif external_parameter(parameter_selector, record_index, field 1) == 0: scale = 1.0
    else: scale = (75 - 5 * (parameter_cls >> 1)) / 100

El lector externo resuelve la tabla por el clasificador (0x8C35B058 ->
0x8C35B21C) y lee registros de 18 bytes con los bytes 0..13 intercambiados.

Uso:
    python3 scripts/recompute_receiver_scale.py <captura.ram> <receiver_selector> \\
        <parameter_selector> <record_index>
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path

BASE = 0x8C000000


def _bytes(ram: bytes, addr: int, size: int) -> bytes:
    off = addr - BASE
    if off < 0 or off + size > len(ram):
        raise ValueError(f"dirección fuera de la imagen: 0x{addr:08X}")
    return ram[off:off + size]


def read8(ram: bytes, addr: int) -> int:
    return _bytes(ram, addr, 1)[0]


def read16(ram: bytes, addr: int) -> int:
    return int.from_bytes(_bytes(ram, addr, 2), "little")


def read32(ram: bytes, addr: int) -> int:
    return int.from_bytes(_bytes(ram, addr, 4), "little")


def sx8(value: int) -> int:
    return value - 256 if value & 0x80 else value


def sx16(value: int) -> int:
    return value - 0x10000 if value & 0x8000 else value


def select_external_parameters(ram: bytes, selector: int) -> int:
    row = read8(ram, 0x8C35B058 + (selector & 0xFFFF))
    return read32(ram, 0x8C35B21C + row * 0x98)


def resolve_external_parameter(ram: bytes, selector: int, index: int) -> int:
    table = select_external_parameters(ram, selector & 0xFF)
    if table == 0:
        return 0
    offset = read16(ram, table + (index & 0xFF) * 2)
    return 0 if offset == 0xFFFF else table + offset


def external_combat_parameter(ram: bytes, selector: int, record: int, field: int) -> int:
    base = resolve_external_parameter(ram, selector, 0)
    field &= 0xFF
    if not base or field >= 16:
        return 0
    base += (record & 0xFFFF) * 18
    if field < 14:
        value = read8(ram, base + (field ^ 1))
        return value if field < 10 else sx8(value)
    return sx16(read16(ram, base + (14 if field == 14 else 16)))


def receiver_scale(ram: bytes, receiver_selector: int, parameter_selector: int,
                   record_index: int) -> dict:
    class_index = (receiver_selector & 0x0C) >> 2
    parameter_class = read8(ram, 0x8C27CBAB + class_index * 0x1F8)
    parameter = external_combat_parameter(ram, parameter_selector, record_index, 1)
    table = select_external_parameters(ram, parameter_selector & 0xFF)
    if parameter_class <= 2:
        scale, reason = 1.0, "parameter_class <= 2"
    elif parameter == 0:
        scale, reason = 1.0, "external parameter field 1 == 0"
    else:
        scale = (75.0 - 5.0 * (parameter_class >> 1)) / 100.0
        reason = "scaled"
    return {"receiver_selector": receiver_selector, "parameter_selector": parameter_selector,
            "record_index": record_index, "class_index": class_index,
            "parameter_class": parameter_class, "external_parameter_field1": parameter,
            "external_parameter_table": table, "scale": scale, "reason": reason}


def damage_parameter_byte(ram: bytes, flags: int) -> dict:
    """El byte que usa el calculador de dano para el receptor (`flags` = charID).

    `uni_resolve_external_parameter(flags, 1)` resuelve la tabla del carcter y
    su registro; el byte alto o bajo de esa palabra (segun el bit 0x100 del
    selector) es el `parameter_byte` de la formula de dano.
    """
    table = select_external_parameters(ram, flags & 0xFF)
    base = resolve_external_parameter(ram, flags, 1)
    packed = read16(ram, base) if base else 0
    return {"flags": flags, "table": table, "record": base,
            "packed": packed, "low_byte": packed & 0xFF, "high_byte": packed >> 8}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ram", type=Path)
    parser.add_argument("receiver_selector", type=lambda v: int(v, 0))
    parser.add_argument("parameter_selector", type=lambda v: int(v, 0))
    parser.add_argument("record_index", type=lambda v: int(v, 0))
    parser.add_argument("--flags", type=lambda v: int(v, 0),
                        help="charID del receptor para el parameter_byte del dano")
    args = parser.parse_args()
    ram = args.ram.read_bytes()
    result = receiver_scale(ram, args.receiver_selector, args.parameter_selector,
                            args.record_index)
    if args.flags:
        result["damage_parameter_byte"] = damage_parameter_byte(ram, args.flags)
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
