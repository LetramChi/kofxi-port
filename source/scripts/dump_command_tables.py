#!/usr/bin/env python3
"""Vuelca las tablas de comando del payload de KOF XI (input de combate).

Las tablas son listas de punteros a cuerpos decodificadores; viven en la ROM de datos y hasta ahora
no habia script de volcado, lo que dejaba la atribucion tabla<->notacion como indeterminable.

Direccion guest -> offset de archivo: offset = direccion - 0x8C000000 - 0xFF00.

El desplazamiento se verifico contra la tabla 0x8C12B3DC, cuya entrada 8 es 0x8C077BFC y la 19
es 0x8C07794C (medido antes por otra via). Las tablas NO son listas de punteros: son arrays de
descriptores de comando empaquetados (p.ej. 0x8C12A2F0 = 0x2000010E para una sola orden).
"""
import struct
import sys
from pathlib import Path

PAYLOAD = Path('decrypted/ax3201p01.fmem1.dec')
BASE = 0x8C000000
SHIFT = 0xFF00  # el fichero lleva cabecera; verificado con 0x8C12B3DC

# tabla -> (cuantas entradas, que la usa o para que sirve)
TABLES = {
    0x8C12B3DC: (21, 'tabla de candidatos de accion (tag/equipo; candidato 8 devuelve 66)'),
    0x8C12B430: (8, 'tabla de candidatos de accion (8)'),
    0x8C12B450: (6, 'tabla de candidatos de accion (6)'),
    0x8C12A1E8: (8, 'cuerpo 0x8C080842 (bloques de direccion)'),
    0x8C12A128: (8, 'cuerpo 0x8C080842 (bloques de direccion)'),
    0x8C12A080: (7, 'cuerpo 0x8C080842 (bloques de direccion)'),
    0x8C12A2F0: (1, 'cuerpo 0x8C080DD0'),
    0x8C12A338: (2, 'cuerpo 0x8C080CD0'),
    0x8C12A368: (5, 'cuerpo 0x8C080D10'),
    0x8C12A3E0: (4, 'cuerpo 0x8C080D84'),
    0x8C12A4E8: (24, 'punteros por (clase dir x clase pulsacion)'),
    0x8C12A524: (24, 'conteos gemelos de 0x8C12A4E8'),
    0x8C12A470: (24, 'punteros por (clase dir x clase pulsacion)'),
    0x8C12A4AC: (24, 'conteos gemelos de 0x8C12A470'),
    0x8C12A494: (24, 'punteros por (clase dir x clase pulsacion)'),
    0x8C12A4D0: (24, 'conteos gemelos de 0x8C12A494'),
    0x8C129888: (5, 'fallback de cuerpos de boton'),
    0x8C129798: (10, 'fallback de cuerpos de boton'),
}


def main() -> int:
    if not PAYLOAD.exists():
        print(f'falta el payload: {PAYLOAD}', file=sys.stderr)
        return 1
    blob = PAYLOAD.read_bytes()
    print(f'payload {PAYLOAD} ({len(blob)} bytes)')
    for table in sorted(TABLES):
        count, why = TABLES[table]
        off = table - BASE - SHIFT
        if off < 0 or off + 4 * count > len(blob):
            print(f'\n0x{table:08X} ({count}) FUERA del payload (offset 0x{off:X})')
            continue
        words = struct.unpack_from(f'<{count}I', blob, off)
        print(f'\n0x{table:08X} ({count}) {why}')
        for i, w in enumerate(words):
            print(f'  [{i:2d}] 0x{w:08X}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
