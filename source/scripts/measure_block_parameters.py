#!/usr/bin/env python3
"""Mide los campos de bloqueo (blockstun y block damage) por acción.

El modo 1 de `0x8C0A55A4` (la rama de bloqueo) usa los campos `0x0B` y `0x02`
del registro externo de 18 bytes, y `0x8C0A5464` calcula el efecto de stun
desde el selector 2.  La estructura del registro:

    base + (record & 0xFFFF) * 18 + (campo ^ 1)

con el valor leido como u8 (campos 0-9) o s8 (campos 10-13).

Salida: TSV con una fila por acción, para el roster entero.
"""
from __future__ import annotations

import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile  # noqa: E402
from uni_combat_tables import (NAME_TO_ID, ROSTER_NAMES, UNI_FILES,  # noqa: E402
                               damage_record_table, param_records)

FIELDS = {
    0x02: "campo 0x02 (block damage, rama modo 1)",
    0x03: "campo 0x03 (damage, categoria 1)",
    0x08: "campo 0x08 (damage, categorias 2-3)",
    0x09: "campo 0x09 (stun del lector 0x8C0A5148)",
    0x0B: "campo 0x0B (usado con 0x02 en la rama modo 1)",
}


def read_field(record: bytes, index: int, field: int) -> int:
    """El valor del campo `field` del registro de 18 bytes."""
    if field >= 16:
        return 0
    offset = (field ^ 1)
    if offset >= len(record):
        return 0
    value = record[offset]
    if field < 10:
        return value
    return value - 256 if value > 127 else value


def main() -> int:
    out = sys.argv[1] if len(sys.argv) > 1 else None
    lines = []
    for name in ROSTER_NAMES:
        path = ROOT / "fs_extracted" / UNI_FILES[NAME_TO_ID[name]]
        if not path.exists():
            continue
        uni = UNIFile.parse(path.read_bytes())
        records = param_records(uni)
        mapping = damage_record_table(uni)
        # el registro de 18 bytes del Sec3 del personaje
        for action in range(0, 400):
            if action >= len(mapping):
                break
            index = mapping[action]
            record = records[index * 18:(index + 1) * 18]
            if len(record) < 18:
                continue
            values = {f: read_field(record, index, f) for f in sorted(FIELDS)}
            lines.append("\t".join([name, str(action), str(index)] +
                                    [str(values[f]) for f in sorted(FIELDS)]))
    header = "\t".join(["personaje", "accion", "registro"] + [FIELDS[f] for f in sorted(FIELDS)])
    text = header + "\n" + "\n".join(lines) + "\n"
    if out:
        Path(out).write_text(text)
        print(f"escrito {out}: {len(lines)} filas")
    else:
        print(text, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
