#!/usr/bin/env python3
"""Resolve SH-4 call sites for the Sec1 getter and its nearby consumers."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct

BASE = 0x8C010000
SIZE = 0x122820
TARGETS = {
    "sec1_getter": 0x8C0BCE94,
    "sec1_base_getter": 0x8C0BCE5C,
    "runtime_parameter_table_selector": 0x8C0BCEE8,
    "d114_parser": 0x8C07D114,
    "runtime_parameter_6byte_record": 0x8C0BD30E,
}

CLASSIFICATIONS = {
    "sec1_getter": "confirmed-uni-sec1",
    "sec1_base_getter": "confirmed-uni-sec1",
    "runtime_parameter_table_selector": "runtime-parameter-route; not-direct-sec3-proof",
    "d114_parser": "confirmed-sec1-consumer",
    "runtime_parameter_6byte_record": "runtime-helper; dynamic-sec3-subtable3-4-edges-confirmed",
}


def long_loads(code: bytes, target: int, base: int = BASE) -> list[dict]:
    rows = []
    for offset in range(0, len(code) - 1, 2):
        instruction = struct.unpack_from("<H", code, offset)[0]
        if instruction >> 12 != 0xD:
            continue
        pool = ((base + offset + 4) & ~3) + (instruction & 0xFF) * 4
        pool_offset = pool - base
        if not 0 <= pool_offset <= len(code) - 4:
            continue
        if struct.unpack_from("<I", code, pool_offset)[0] != target:
            continue
        register = (instruction >> 8) & 0xF
        next_word = struct.unpack_from("<H", code, offset + 2)[0]
        rows.append({
            "load": hex(base + offset),
            "call": hex(base + offset + 2)
            if next_word == (0x400B | register << 8) else None,
            "pool": hex(pool),
            "register": register,
        })
    return rows


def direct_bsr(code: bytes, target: int, base: int = BASE) -> list[str]:
    rows = []
    for offset in range(0, len(code) - 1, 2):
        instruction = struct.unpack_from("<H", code, offset)[0]
        if instruction >> 12 != 0xB:
            continue
        displacement = instruction & 0xFFF
        if displacement & 0x800:
            displacement -= 0x1000
        if base + offset + 4 + 2 * displacement == target:
            rows.append(hex(base + offset))
    return rows


def audit(image: Path) -> dict:
    raw = image.read_bytes()
    if len(raw) < 256 + SIZE:
        raise ValueError("truncated code image")
    code = raw[256:256 + SIZE]
    result = {
        "image_sha256": hashlib.sha256(raw).hexdigest(),
        "code_base": hex(BASE),
        "code_size": SIZE,
        "targets": {},
        "limit": "mov.l literal loads and direct bsr targets are statically resolved; indirect calls through tables or computed addresses are not attributed.",
    }
    for name, target in TARGETS.items():
        loads = long_loads(code, target)
        result["targets"][name] = {
            "address": hex(target),
            "classification": CLASSIFICATIONS[name],
            "literal_loads": loads,
            "direct_bsr": direct_bsr(code, target),
            "literal_load_count": len(loads),
            "literal_adjacent_jsr_count": sum(row["call"] is not None for row in loads),
        }
    return result


def markdown(result: dict) -> str:
    lines = [
        "# Callers estáticos de Sec1 y rutas de parámetros",
        "",
        "Barrido directo sobre la imagen SH-4 descifrada. Se resuelven pools de `mov.l @(disp,PC),Rn` y ramas `bsr`.",
        "",
        "| Símbolo | Dirección | Clasificación | `mov.l` literal | `jsr` adyacente | `bsr` directo |",
        "|---|---:|---|---:|---:|---:|",
    ]
    for name, row in result["targets"].items():
        lines.append(f"| {name} | `{row['address']}` | {row['classification']} | "
                     f"{row['literal_load_count']} | "
                     f"{row['literal_adjacent_jsr_count']} | {len(row['direct_bsr'])} |")
    lines += [
        "",
        "## Resultado relevante",
        "",
        "`0x8C07D114` tiene cuatro cargas literales seguidas de `jsr` y un `bsr` directo en `0x8C07CE94`: cinco sitios estáticos en total. Las cuatro cargas corresponden a `0x8C080EC6`, `0x8C08143E`, `0x8C0BB0B6` y `0x8C0BB1C0`.",
        "",
        "`0x8C0BCE94` tiene cinco cargas literales seguidas de `jsr`; una es la llamada interna de D114 y cuatro son las ramas del wrapper `0x8C07D494`. Su getter base `0x8C0BCE5C` tiene un `bsr` directo en `0x8C0BCEAA`.",
        "`0x8C0BCEE8` y `0x8C0BD30E` se conservan en este barrido como rutas de parámetros runtime. La decompilación Ghidra actual no demuestra que sean getters directos de Sec3; los resultados históricos que los etiquetan así requieren revalidación.",
        "",
        "## Límite",
        "",
        result["limit"],
        "",
    ]
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("image", type=Path)
    parser.add_argument("--json", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    result = audit(args.image)
    args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(markdown(result), encoding="utf-8")
    print(json.dumps({name: {
        "literal_loads": row["literal_load_count"],
        "direct_bsr": len(row["direct_bsr"]),
    } for name, row in result["targets"].items()}, indent=2))


if __name__ == "__main__":
    main()
