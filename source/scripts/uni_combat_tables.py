#!/usr/bin/env python3
"""Extrae de forma estática las dos tablas de combate que viven en el UNI.

El motor construye al arrancar, por personaje, dos estructuras que el juego
consulta en cada golpe y en cada transición:

1. **La tabla de clases por acción** (`uni_action_classification`,
   `0x8C0B6388`). El runtime la resuelve con
   `base = read32(0x8C35B1FC + fila*0x98)`, luego un doble indirección por
   variante (`actor+0xF7`) y lee `read8(base + 80 + accion)`. El nibble alto de
   ese byte indexa la tabla global `0x8C111630`, que traduce a la clase de
   contexto (0x00..0x60).

   El bloque del que salen es el **bloque de configuración del UNI** (sección 0,
   el bloque que empieza en `config_offset`): el runtime lo copia tal cual a
   RAM. La variante 0 usa el desplazamiento `u16(config)` y las siguientes
   usan `u16(config + variante*2)`, con `0xFFFF` como fin de lista.

2. **La tabla de parámetros de 18 bytes por registro** (la que lee el daño).
   `uni_read_external_combat_parameter` resuelve la base con
   `tabla + u16(tabla)` y avanza `registro * 18` bytes; los campos se leen en
   los bytes cruzados (`campo` -> byte `campo^1`). Esa zona es, byte a byte, la
   **Sec3 secuencia 0** del personaje: 64 registros de 18 bytes.

   Con `category = 0` el daño base es el **campo 2** del registro.  El hitstun
   efectivo es el **campo 6 menos uno** (medido en 15/15 golpes de Ash y Shen
   Woo, e independiente del receptor).

Verificación: `--verify-ram` compara lo extraído del UNI con una imagen de RAM
del runtime, byte a byte.

Uso:
    python3 scripts/uni_combat_tables.py --list
    python3 scripts/uni_combat_tables.py ash --json /tmp/ash-tables.json
    python3 scripts/uni_combat_tables.py --all --out-dir artifacts/uni-tables
    python3 scripts/uni_combat_tables.py ash --verify-ram captura.ram
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

# Tabla global del motor (0x8C111630): nibble alto -> clase de contexto.
# Se copió de una imagen de RAM del recomp; ver
# docs/research/runtime/uni-combat-tables-static-2026-10-20.md.
NIBBLE_TO_CLASS = {
    0x0: 0x00, 0x1: 0x10, 0x2: 0x20, 0x3: 0x30,
    0x4: 0x40, 0x5: 0x50, 0x6: 0x60, 0x7: 0x10,
    0x8: 0x10, 0x9: 0x00, 0xA: 0x10, 0xB: 0x10,
    0xC: 0x00, 0xD: 0x00, 0xE: 0x00, 0xF: 0x00,
}

# Roster: índice de personaje -> nombre corto.  El fichero UNI del personaje
# `id` es `{(2*id+4):04X}_{id:04X}.UNI` (el índice en la ROM), igual que usa
# `webapp/kofxi_web/etl/extractors.py` (`rom_uni_index`).
ROSTER_NAMES = [
    "ash", "oswald", "shen-woo", "elisabeth", "duo-lon", "benimaru", "terry",
    "kim", "duck-king", "ryo", "yuri", "king", "b-jenet", "gato", "tizoc",
    "ralf", "clark", "whip", "athena", "kensou", "momoko", "vanessa",
    "blue-mary", "ramon", "malin", "kasumi", "eiji", "k-prime", "kula",
    "maxima", "kyo", "iori", "shingo", "gai", "hayate", "adelheid", "silber",
    "jyazu", "shion", "magaki",
]
NAME_TO_ID = {name: index for index, name in enumerate(ROSTER_NAMES)}


# Los ficheros UNI del roster, por índice de personaje.  El nombre no sigue la
# regla `2*id+4` (hay huecos en la numeracion de la ROM), asi que el mapeo se
# toma del listado real del directorio.
UNI_FILES = [
    "0004_0000.UNI", "0006_0001.UNI", "0008_0002.UNI", "0010_0003.UNI",
    "0012_0004.UNI", "0014_0005.UNI", "0016_0006.UNI", "0018_0007.UNI",
    "0020_0008.UNI", "0022_0009.UNI", "0024_000A.UNI", "0026_000B.UNI",
    "0028_000C.UNI", "0030_000D.UNI", "0032_000E.UNI", "0034_000F.UNI",
    "0036_0010.UNI", "0038_0011.UNI", "0040_0012.UNI", "0042_0013.UNI",
    "0044_0014.UNI", "0046_0015.UNI", "0048_0016.UNI", "0050_0017.UNI",
    "0052_0018.UNI", "0054_0019.UNI", "0056_001A.UNI", "0058_001B.UNI",
    "0060_001C.UNI", "0062_001D.UNI", "0064_001E.UNI", "0066_001F.UNI",
    "0068_0020.UNI", "0070_0021.UNI", "0072_0022.UNI", "0074_0023.UNI",
    "0076_0024.UNI", "0078_0025.UNI", "0080_0026.UNI", "0082_0027.UNI",
]


def uni_filename(char_id: int) -> str:
    return UNI_FILES[char_id]

CLASS_OFFSET = 80          # la clase se lee en base + 80 + accion
PARAM_RECORD_SIZE = 18     # registros de la tabla de parámetros
PARAM_FIELD_COUNT = 16
CLASS_TABLE_SAMPLE = 1024  # acciones muestreadas por variante


def uni_path(name: str, root: Path) -> Path:
    return root / "fs_extracted" / uni_filename(NAME_TO_ID[name])


def variant_bases(raw: bytes, config_offset: int) -> list[tuple[int, int]]:
    """(variante, offset) de la tabla de clases, tal y como la resuelve el runtime.

    El runtime copia el bloque de configuración a RAM y aplica el doble
    indirección:
        base = config + u16(config + variante*2)   (0xFFFF -> u16(config))
        base = base + u16(base)
    y lee la clase en base + 80 + accion.
    """
    out = []
    variant = 0
    while variant < 256:
        offset = struct.unpack_from("<H", raw, config_offset + variant * 2)[0]
        if offset == 0xFFFF:
            offset = struct.unpack_from("<H", raw, config_offset)[0]
        base = config_offset + offset
        if base + 2 > len(raw):
            break
        base += struct.unpack_from("<H", raw, base)[0]
        if base + CLASS_OFFSET >= len(raw):
            break
        out.append((variant, base))
        nxt = struct.unpack_from("<H", raw, config_offset + (variant + 1) * 2)[0]
        if nxt == 0xFFFF:
            break
        variant += 1
    return out


def sec17_tables(uni: UNIFile) -> list[tuple[int, int]]:
    """Runs de datos de Sec17: [(inicio, fin)] de bytes no-0xFF.

    Sec17 tiene dos tablas: la primera es un índice por acción (animación o
    entrada de Sec4) y la segunda es el **registro de daño por acción**, el
    byte que el guest pasa a `uni_combat_compute_damage_effect` como
    `record_index`.
    """
    data = uni.sections[17].data
    runs = []
    index = 0
    while index < len(data):
        if data[index] != 0xFF:
            end = index
            while end < len(data) and data[end] != 0xFF:
                end += 1
            if end - index > 100:
                runs.append((index, end))
            index = end
        else:
            index += 1
    return runs


def damage_record_table(uni: UNIFile) -> tuple[int, bytes]:
    """(offset en Sec17, tabla acción -> registro de daño)."""
    runs = sec17_tables(uni)
    if len(runs) < 2:
        raise ValueError("Sec17 sin la segunda tabla (registro de daño)")
    start, end = runs[-1]
    return start, uni.sections[17].data[start:end]


def param_records(raw: bytes, uni: UNIFile) -> bytes:
    """Los 64 registros de 18 bytes: la Sec3 secuencia 0 del personaje."""
    sec3 = uni.sections[3].data
    offsets = []
    pos = 0
    while pos + 2 <= len(sec3):
        value = struct.unpack_from("<H", sec3, pos)[0]
        if value == 0xFFFF:
            break
        offsets.append(value)
        pos += 2
    if not offsets:
        raise ValueError("Sec3 sin directorio")
    start = offsets[0]
    end = offsets[1] if len(offsets) > 1 else len(sec3)
    return sec3[start:end]


def decode_record(record: bytes) -> dict:
    """Los 18 bytes con el contrato de bytes cruzados del runtime."""
    fields = {}
    for field in range(PARAM_FIELD_COUNT):
        if field < 14:
            value = record[field ^ 1]
            if field >= 10 and value & 0x80:
                value -= 0x100
        else:
            value = struct.unpack_from("<H", record, 14 if field == 14 else 16)[0]
            if value & 0x8000:
                value -= 0x10000
        fields[field] = value
    return fields


def character_tables(name: str, root: Path) -> dict:
    path = uni_path(name, root)
    raw = path.read_bytes()
    uni = UNIFile.parse(raw)
    if uni.config_offset is None:
        raise ValueError(f"{name}: sin bloque de configuración")
    classes = {}
    for variant, base in variant_bases(raw, uni.config_offset):
        table = raw[base + CLASS_OFFSET:base + CLASS_OFFSET + CLASS_TABLE_SAMPLE]
        classes[variant] = {
            "block_offset": base,
            "class_nibbles": [byte >> 4 for byte in table],
            "classes": [NIBBLE_TO_CLASS[byte >> 4] for byte in table],
            "raw": list(table),
        }
    records = param_records(raw, uni)
    damage_start, damage_table = damage_record_table(uni)
    decoded = []
    for index in range(len(records) // PARAM_RECORD_SIZE):
        block = records[index * PARAM_RECORD_SIZE:(index + 1) * PARAM_RECORD_SIZE]
        fields = decode_record(block)
        decoded.append({
            "index": index,
            "bytes": list(block),
            "fields": fields,
            "damage_base_category0": fields[2],
        })
    # El daño base de cada acción se calcula con las tres piezas: la tabla de
    # Sec17 (acción -> registro), los 64 registros de 18 bytes de la Sec3 seq0
    # y el contrato de bytes cruzados (el campo 2 es el daño base con
    # category = 0).
    base_damage = []
    stun = []
    for action, record in enumerate(damage_table):
        if record * PARAM_RECORD_SIZE + 3 >= len(records):
            base_damage.append(None)
            stun.append(None)
            continue
        base = records[record * PARAM_RECORD_SIZE:(record + 1) * PARAM_RECORD_SIZE]
        base_damage.append(base[3])          # campo 2 (byte 3): daño base, category 0
        stun.append(base[7] - 1)              # campo 6 (byte 7): hitstun efectivo
    return {
        "character": name,
        "char_id": NAME_TO_ID[name],
        "file": path.name,
        "config_offset": uni.config_offset,
        "class_variants": classes,
        "param_records": decoded,
        "param_record_count": len(decoded),
        "damage_record_table_offset": damage_start,
        "damage_record_table": list(damage_table),
        "base_damage_per_action": base_damage,
        "stun_per_action": stun,
    }


def verify_against_ram(result: dict, ram_path: Path) -> dict:
    """Compara las tablas del UNI con lo que el runtime tiene en RAM."""
    ram = ram_path.read_bytes()
    base = 0x8C000000
    char_id = result["char_id"]

    def read(addr: int, size: int) -> bytes:
        off = addr - base
        if off < 0 or off + size > len(ram):
            raise ValueError(f"dirección fuera de la imagen: 0x{addr:08X}")
        return ram[off:off + size]

    def read8(addr: int) -> int:
        return read(addr, 1)[0]

    def read16(addr: int) -> int:
        return struct.unpack("<H", read(addr, 2))[0]

    def read32(addr: int) -> int:
        return struct.unpack("<I", read(addr, 4))[0]

    report: dict = {"char_id": char_id}
    row = read8(0x8C35B058 + char_id)
    report["row"] = row
    file_bytes = _file_bytes(result)

    # (1) el bloque de metadatos es una copia del bloque de configuración
    meta = read32(0x8C35B1FC + row * 0x98)
    report["metadata_base"] = meta
    config = result["config_offset"]
    # La copia en RAM tiene el mismo contenido que el bloque del UNI.
    copy_len = 1024
    report["config_block_identical"] = (
        read(meta, copy_len) == file_bytes[config:config + copy_len]
    )

    # (2) la tabla de clases, resuelta en RAM como en runtime
    variant0 = result["class_variants"][0]
    offset = read16(meta + 0)
    if offset == 0xFFFF:
        offset = read16(meta)
    ram_base = meta + offset
    ram_base += read16(ram_base)
    report["class_base_runtime"] = ram_base
    report["class_base_uni"] = config + variant0["block_offset"] - config
    ram_classes = read(ram_base + CLASS_OFFSET, 256)
    report["class_table_identical"] = list(ram_classes) == variant0["raw"][:256]

    # (3) la tabla de parámetros de 18 bytes
    table = read32(0x8C35B21C + row * 0x98)
    report["param_table"] = table
    param_base = table + read16(table)
    report["param_base"] = param_base
    count = result["param_record_count"] * PARAM_RECORD_SIZE
    unioff = _param_offset(result)
    report["param_table_identical"] = (
        read(param_base, count) == _file_bytes(result)[unioff:unioff + count]
    )
    return report


_FILE_CACHE: dict[str, bytes] = {}


def _file_bytes(result: dict) -> bytes:
    path = result.get("_path")
    if path is None:
        raise ValueError("falta la ruta del fichero")
    if path not in _FILE_CACHE:
        _FILE_CACHE[path] = Path(path).read_bytes()
    return _FILE_CACHE[path]


def _param_offset(result: dict) -> int:
    """Offset absoluto en el fichero del bloque de parámetros (Sec3 seq0)."""
    raw = _file_bytes(result)
    uni = UNIFile.parse(raw)
    sec3 = uni.sections[3]
    offsets = []
    pos = 0
    while pos + 2 <= len(sec3.data):
        value = struct.unpack_from("<H", sec3.data, pos)[0]
        if value == 0xFFFF:
            break
        offsets.append(value)
        pos += 2
    return sec3.offset + offsets[0]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("characters", nargs="*")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--json", type=Path)
    parser.add_argument("--out-dir", type=Path)
    parser.add_argument("--verify-ram", type=Path)
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()

    if args.list:
        for index, name in enumerate(ROSTER_NAMES):
            print(f"{index:2d} {name:12s} {uni_filename(index)}")
        return 0

    names = list(ROSTER_NAMES) if args.all else args.characters
    if not names:
        parser.error("indica al menos un personaje (o --all)")
    results = []
    for name in names:
        try:
            result = character_tables(name, args.root)
        except (OSError, ValueError) as exc:
            print(f"{name}: error {exc}")
            continue
        result["_path"] = str(uni_path(name, args.root))
        results.append(result)
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            payload = {k: v for k, v in result.items() if k != "_path"}
            args.json.write_text(json.dumps(payload, indent=1))
        if args.out_dir:
            args.out_dir.mkdir(parents=True, exist_ok=True)
            payload = {k: v for k, v in result.items() if k != "_path"}
            (args.out_dir / f"{name}.json").write_text(json.dumps(payload, indent=1))
        variant0 = result["class_variants"][0]
        counts: dict[int, int] = {}
        for value in variant0["classes"]:
            counts[value] = counts.get(value, 0) + 1
        print(f"{name}: {len(result['class_variants'])} variante(s) de clases, "
              f"{result['param_record_count']} registros de parámetros, "
              f"clases(v0)={ {hex(k): v for k, v in sorted(counts.items())} }")
    if args.verify_ram and results:
        print(json.dumps(verify_against_ram(results[0], args.verify_ram), indent=1))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
