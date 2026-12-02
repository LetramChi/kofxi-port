#!/usr/bin/env python3
"""Decodifica las tablas de comandos por personaje (seccion 1 del UNI o RAM).

Estructura levantada el 12-nov-2026 (ver
``docs/research/runtime/r01-command-tables-207-210-2026-11-12.md``):

    row   = u8[0x8C35B058 + char]
    block = u32[0x8C35B1F8 + row*0x98]

    lista n (n = 0..3) = block + u16[block + n*2]
        lista de indices u16 LE con el indice en el byte alto, fin 0xFFFF
        (el juego hace ``u16[ptr] >> 8`` en ``0x8C07CE88``)

    metadatos = block + u16[block + 8]
        u16 count, despues count registros de 22 bytes (11 u16 LE)
        campo 0 del registro = actionID

``0x8C0BCE5C(char)`` resuelve el bloque, ``0x8C0BCE94(char, n)`` la lista,
``0x8C07D494(char, n)`` elige lista, ``0x8C07D114(char, indice, out)``
parsea el registro y ``0x8C07CD44(actor, n)`` recorre la lista en orden de
prioridad llamando a los 12 emparejadores de ``0x8C12A440``.

Uso:
    python3 scripts/decode_command_tables.py --ram captura.ram
    python3 scripts/decode_command_tables.py --uni fs_extracted/0032_000E.UNI
    python3 scripts/decode_command_tables.py --ram a.ram --ram b.ram --json salida.json

La seccion 1 del .UNI es la tabla de comandos del formato; el bloque de RAM
es una copia. Los patrones de comando que referencia el campo f1 viven en el
archivo global ``cmndlist.cib`` (ver
``docs/research/runtime/uni-command-list-and-effect-banks-2026-11-12.md``).
"""

from __future__ import annotations

import argparse
import json
import struct
from pathlib import Path

DEFAULT_RAM_BASE = 0x8C000000
ROW_TABLE = 0x8C35B058
BLOCK_TABLE = 0x8C35B1F8
BLOCK_STRIDE = 0x98
RECORD_SIZE = 22
RECORD_WORDS = RECORD_SIZE // 2
MAX_LIST = 4096

CHAR_NAMES = {
    0x00: "Ash", 0x01: "Oswald", 0x02: "Shen Woo", 0x03: "Elisabeth",
    0x04: "Duo Lon", 0x05: "Benimaru", 0x06: "Terry", 0x07: "Kim",
    0x08: "Duck King", 0x09: "Ryo", 0x0A: "Yuri", 0x0B: "King",
    0x0C: "B. Jenet", 0x0D: "Gato", 0x0E: "Tizoc", 0x0F: "Ralf",
    0x10: "Clark", 0x11: "Whip", 0x12: "Athena", 0x13: "Kensou",
    0x14: "Momoko", 0x15: "Vanessa", 0x16: "Mary", 0x17: "Ramon",
    0x18: "Malin", 0x19: "Kasumi", 0x1A: "Eiji", 0x1B: "K'",
    0x1C: "Kula", 0x1D: "Maxima", 0x1E: "Kyo", 0x1F: "Iori",
    0x20: "Shingo", 0x21: "Gai", 0x22: "Hayate", 0x23: "Adelheid",
    0x24: "Silber", 0x25: "Jyazu", 0x26: "Shion", 0x27: "Magaki",
}


class Ram:
    def __init__(self, path: Path, base: int) -> None:
        self.data = path.read_bytes()
        self.base = base

    def in_range(self, addr: int, size: int = 1) -> bool:
        return self.base <= addr and addr + size <= self.base + len(self.data)

    def u8(self, addr: int) -> int:
        return self.data[addr - self.base]

    def u16(self, addr: int) -> int:
        return struct.unpack_from("<H", self.data, addr - self.base)[0]

    def u32(self, addr: int) -> int:
        return struct.unpack_from("<I", self.data, addr - self.base)[0]

    def u16_be(self, addr: int) -> int:
        return struct.unpack_from(">H", self.data, addr - self.base)[0]


def block_of(ram: Ram, char: int) -> tuple[int, int]:
    row = ram.u8(ROW_TABLE + char)
    return ram.u32(BLOCK_TABLE + row * BLOCK_STRIDE), row


def read_list(ram: Ram, addr: int) -> list[int]:
    """Lista de indices u16 LE con el indice en el byte alto, fin 0xFFFF.

    El juego lee ``u16[ptr]`` y hace ``shlr8`` antes de pasarlo a
    ``0x8C07D114`` (``0x8C07CE88``), asi que ``0x1D80`` es el indice 0x1D.
    """
    out: list[int] = []
    for i in range(MAX_LIST):
        value = ram.u16(addr + i * 2)
        if value == 0xFFFF:
            break
        out.append(value >> 8)
    return out


def read_metadata(ram: Ram, addr: int) -> list[dict]:
    count = ram.u16(addr)
    records = []
    for i in range(count):
        off = addr + 2 + i * RECORD_SIZE
        if not ram.in_range(off, RECORD_SIZE):
            break
        words = struct.unpack_from("<11H", ram.data, off - ram.base)
        records.append({
            "index": i,
            "action": words[0],
            "words": list(words),
        })
    return records


def parse_block(ram: Ram, block: int) -> dict:
    """Parsea un bloque con el layout de la seccion 1 del UNI."""
    lists = []
    for n in range(4):
        lists.append(read_list(ram, block + ram.u16(block + n * 2)))
    meta_addr = block + ram.u16(block + 8)
    records = read_metadata(ram, meta_addr)
    return {
        "valid": True,
        "lists": lists,
        "metadata_addr": meta_addr,
        "records": records,
        "actions": [r["action"] for r in records],
    }


def decode(ram: Ram, char: int) -> dict:
    block, row = block_of(ram, char)
    entry: dict = {
        "char": char,
        "name": CHAR_NAMES.get(char, f"0x{char:02X}"),
        "row": row,
        "block": block,
        "valid": False,
    }
    if block == 0 or not ram.in_range(block, 0x10):
        return entry
    entry.update(parse_block(ram, block))
    return entry


def uni_sections(data: bytes) -> dict[int, tuple[int, int]]:
    """Directorio del UNI: id -> (offset, tamano)."""
    count = struct.unpack_from("<I", data, 0)[0]
    raw_offsets = {}
    for i in range(count):
        raw = struct.unpack_from("<I", data, 4 + i * 4)[0]
        raw_offsets[(raw >> 24) & 0xFF] = raw & 0x00FFFFFF
    ordered = sorted(raw_offsets.items(), key=lambda item: item[1])
    out = {}
    for i, (sid, off) in enumerate(ordered):
        end = ordered[i + 1][1] if i + 1 < len(ordered) else len(data)
        out[sid] = (off, end - off)
    return out


def decode_uni(path: Path, char: int | None = None) -> dict:
    """Decodifica la seccion 1 (tabla de comandos) de un .UNI."""
    data = path.read_bytes()
    sections = uni_sections(data)
    if char is None:
        char = int(path.stem.split("_")[1], 16)
    entry: dict = {
        "char": char,
        "name": CHAR_NAMES.get(char, f"0x{char:02X}"),
        "row": None,
        "block": None,
        "valid": False,
        "uni": str(path),
    }
    if 1 not in sections:
        return entry
    off, size = sections[1]
    section = data[off:off + size]
    ram = Ram.__new__(Ram)
    ram.data = section
    ram.base = 0
    entry["block"] = off
    entry.update(parse_block(ram, 0))
    return entry


def read_cib(path: Path) -> list[dict]:
    """Lee cmndlist.cib: u16 count + offsets + (u16 grupos + grupos*3 u16)."""
    data = path.read_bytes()
    count = struct.unpack_from("<H", data, 0)[0]
    offsets = [struct.unpack_from("<H", data, 2 + i * 2)[0] for i in range(count)]
    entries = []
    for i, start in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < count else len(data)
        words = [struct.unpack_from("<H", data, start + j * 2)[0]
                 for j in range((end - start) // 2)]
        groups = [tuple(words[1 + j * 3:4 + j * 3]) for j in range(words[0])] \
            if words and len(words) == 1 + words[0] * 3 else []
        entries.append({"index": i, "offset": start, "groups": groups,
                        "words": words})
    return entries


def cib_usage(result: list[dict], cib: list[dict]) -> dict[int, list[str]]:
    """Mapea indice CIB -> acciones que lo usan (f1 + 221 mod 256)."""
    use: dict[int, list[str]] = {}
    for entry in result:
        if not entry.get("valid"):
            continue
        for record in entry["records"]:
            f1 = record["words"][1] & 0xFF
            if f1 < 35:
                continue
            index = (f1 + 221) & 0xFF
            if index >= len(cib):
                continue
            use.setdefault(index, []).append(
                f"{entry['name']}:{record['action']}(f1={f1})")
    return use


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--ram", type=Path, action="append",
                    help="captura RAM; repetible para fusionar varias partidas")
    ap.add_argument("--uni", type=Path, action="append",
                    help="archivo .UNI (seccion 1); repetible")
    ap.add_argument("--cib", type=Path,
                    help="cmndlist.cib; imprime las entradas usadas por f1")
    ap.add_argument("--base", type=lambda s: int(s, 0), default=DEFAULT_RAM_BASE)
    ap.add_argument("--char", type=lambda s: int(s, 0), action="append",
                    help="personaje a decodificar (repetible); por defecto 0x00..0x27")
    ap.add_argument("--json", type=Path)
    args = ap.parse_args()
    if not args.ram and not args.uni:
        ap.error("indica al menos un --ram o un --uni")

    chars = args.char if args.char else list(range(0x28))
    merged: dict[int, dict] = {}
    for path in args.uni or []:
        entry = decode_uni(path)
        if entry["char"] in chars and (entry["valid"] or entry["char"] not in merged):
            merged[entry["char"]] = entry
    for path in args.ram or []:
        ram = Ram(path, args.base)
        for char in chars:
            if char in merged and merged[char]["valid"]:
                continue
            entry = decode(ram, char)
            entry["ram"] = str(path)
            if entry["valid"] or char not in merged:
                merged[char] = entry
    result = [merged[c] for c in chars if c in merged]

    for entry in result:
        if not entry["valid"]:
            source = entry.get("uni") or entry.get("ram") or ""
            print(f"{entry['char']:02X} {entry['name']:<10} "
                  f"(sin tabla de comandos: {source})")
            continue
        lists = entry["lists"]
        where = entry.get("uni") or f"fila {entry['row']:3d} bloque {entry['block']:08X}"
        print(f"{entry['char']:02X} {entry['name']:<10} {where} listas "
              f"{[len(v) for v in lists]} meta {len(entry['records'])}")
        print(f"   acciones: {entry['actions']}")
        for n, values in enumerate(lists):
            if values:
                print(f"   lista {n}: {values}")

    if args.cib:
        cib = read_cib(args.cib)
        use = cib_usage(result, cib)
        print(f"\n== cmndlist.cib ({len(cib)} entradas, {len(use)} usadas)")
        for index in sorted(use):
            groups = cib[index]["groups"]
            print(f"CIB[{index:3d}] c={len(groups):2d} usada por {len(use[index]):3d}: "
                  f"{groups}")
            print(f"        {', '.join(use[index][:10])}"
                  f"{' ...' if len(use[index]) > 10 else ''}")

    if args.json:
        args.json.write_text(json.dumps(result, indent=2) + "\n")
        print(f"\nJSON: {args.json}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
