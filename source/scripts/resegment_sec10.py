#!/usr/bin/env python3
"""Re-segmenta una animacion de la Seccion 10 con el algoritmo EXACTO del
runtime (uni_decode_animation, decomp/kofxi/src/uni.c:3912) y lo compara con
la segmentacion heuristica del parser del webapp (src/pal_uni_parser.py).

El punto: el parser corta el "extra" avanzando a 2 bytes hasta hallar una
firma de record; el runtime consume una cantidad determinista de bytes segun
xflags. Cuando ambas difieren, el parser se traga records reales.

Uso: python3 scripts/resegment_sec10.py <uni> <anim_id>
"""
from __future__ import annotations

import argparse
import json
import struct
from pathlib import Path

# Anchuras de los handlers del nibble bajo (bits 0..11 de xflags), de
# scripts/describe_runtime_extra_handlers.py (LIVE_TABLES low-nibble).
LOW_NIBBLE_WIDTH = (0, 0, 2, 2, 4, 2, 4, 2, 2, 2, 4, 6, 0, 0, 2, 4)
# Tabla primaria (second_extras por descriptor), indexada por slot+0x18.
PRIMARY_WIDTH = (0, 0, 0, 0, 0, 2, 2, 4, 4, 4, 6, 6, 6, 0, 0, 0)


def u8(data: bytes, pos: int) -> int:
    return data[pos] if 0 <= pos < len(data) else 0


def u16(data: bytes, pos: int) -> int:
    # Lectura tolerante: un record truncado al final de la seccion no debe
    # reventar el barrido (devuelve 0 y el bucle termina).
    if pos < 0 or pos + 2 > len(data):
        return 0
    return struct.unpack_from("<H", data, pos)[0]


def runtime_records(data: bytes, start: int, end: int, limit: int = 400):
    """Devuelve [(offset, length, dur, flags, fid, xflags)] segun el runtime.

    Un record necesita al menos 20 B (12 fijos + descriptor 0 (6) + xflags (2)),
    asi que el barrido se detiene si no caben; el resto (si lo hay) es cola.
    Ninguna lectura cruza ``end`` (fin de la animacion).
    """
    data = data[:end]
    pos = start
    out = []
    while pos + 20 <= end and len(out) < limit:
        begin = pos
        dur = u8(data, pos)
        flags = u8(data, pos + 1)
        pos += 2
        body = data[pos:pos + 10].ljust(10, b"\x00")   # state+0x16..0x1F
        pos += 10
        # 3 descriptor slots (bit0 siempre; bits 1/2 segun body[8])
        active = 1
        if body[8] & 0x10:
            active = 3
        if body[8] & 0x20:
            active |= 4
        slot18 = []
        for index in range(3):
            if not (active & (1 << index)):
                slot18.append(None)
                continue
            word3 = u16(data, pos + 4)
            slot18.append((word3 >> 8) >> 4 & 0xF)
            pos += 6
        # xflags
        xflags = u16(data, pos)
        pos += 2
        # cajas: bits 0..5 de body[6] (state+0x1C)
        for index in range(6):
            if body[6] & (1 << index):
                pos += 6
        # second_extras por descriptor activo
        for index in range(3):
            if slot18[index] is not None:
                pos += PRIMARY_WIDTH[slot18[index]]
        # low-nibble handlers: bits 4..7, luego bits 0..3
        pos += LOW_NIBBLE_WIDTH[(xflags >> 4) & 0xF]
        pos += LOW_NIBBLE_WIDTH[xflags & 0xF]
        # 0x4000 loop
        if xflags & 0x4000:
            while True:
                value = u16(data, pos + 2)
                pos += 4
                if not (value & 0x2000):
                    break
        # 0x8000 loop
        if xflags & 0x8000:
            while True:
                word = u16(data, pos + 2)
                pos += 4
                if not (word & 0x8000):
                    break
        span_end = min(pos, end)
        if data[begin] == 0xFF and all(b == 0xFF for b in data[begin:span_end]):
            # Relleno de alineacion al final de la seccion: el contenedor nunca
            # guarda un registro real asi (14 slots de cola en el corpus).
            pos = begin
            break
        out.append({"offset": begin, "length": span_end - begin,
                    "duration": dur,
                    "flags": flags, "fid": u16(data, begin + 16) & 0x3FF,
                    "fid_word": u16(data, begin + 16),
                    "xflags": xflags})
        if flags & 0x80:
            break
        if pos > end:
            # El record declaro mas bytes de los que quedan en la animacion:
            # no seguimos (dato inconsistente al final de la seccion).
            break
    return out, pos


def section10_base(data: bytes) -> int:
    """Offset de fichero del inicio de la Seccion 10 (directorio del UNI)."""
    num_entries = struct.unpack_from("<I", data, 0)[0]
    table_end = 4 + num_entries * 4
    best = None
    for pos in range(4, table_end, 4):
        raw = struct.unpack_from("<I", data, pos)[0]
        sid = (raw >> 24) & 0xFF
        soff = raw & 0x00FFFFFF
        if sid == 10:
            best = soff
    return best


def parser_start_ok(data: bytes, pos: int) -> bool:
    if pos + 20 > len(data):
        return False
    b4 = data[pos + 4]
    if (b4 & 0x07) != 0x07 or (b4 & 0x30) != 0:
        return False
    fid = u16(data, pos + 16)
    return (fid >> 12) in (0, 1) and (fid & 0xFFF) < 1024


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("uni")
    ap.add_argument("anim", type=int)
    ap.add_argument("--mapped", default=None,
                    help="sidecar UNI.mapped.json para tomar start/end y records")
    args = ap.parse_args()

    data = Path(args.uni).read_bytes()
    if args.mapped:
        side = json.loads(Path(args.mapped).read_text())
        anims = {a["anim_id"]: a for a in side["maps"]["sec10"]["animations"]}
        a = anims[args.anim]
        offs = [r["offset"] for r in a["records"]]
        start = min(offs)
        end = start + a["size"]
        base = section10_base(data)
        print(f"sidecar: anim {args.anim} start={start} end={end} "
              f"size={a['size']} base_sec10={base}")
        print("records del parser (offsets):",
              [r["offset"] for r in a["records"]])
        records, stop = runtime_records(data, base + start, base + end)
        print(f"\nruntime: {len(records)} records, termina en {stop - base} "
              f"(fin esperado {end})")
        for i, r in enumerate(records):
            print(f"  r{i:>2} off={r['offset']-base:>6} len={r['length']:>3} "
                  f"dur={r['duration']:>2} flags={r['flags']:#04x} "
                  f"fid={r['fid']:>4} xflags={r['xflags']:#06x}"
                  f" parser_ok={parser_start_ok(data, r['offset'])}")
        # diff con parser
        pr = [r["offset"] for r in a["records"]]
        rt = [r["offset"] - base for r in records]
        print("\nparser   :", pr)
        print("runtime  :", rt)
        print("solo parser :", [x for x in pr if x not in rt])
        print("solo runtime:", [x for x in rt if x not in pr])
    else:
        records, stop = runtime_records(data, 0, len(data))
        for r in records:
            print(r)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
