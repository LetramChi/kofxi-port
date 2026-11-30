#!/usr/bin/env python3
"""
hunt_act_dispatch.py — Busca la tabla actionID -> entrada de Sección 4 en el
archivo UNI completo (incluye header/config y todas las secciones).

Prueba 3 codificaciones del valor:
  A) índice de entrada (0..count-1)
  B) offset crudo de la tabla de Sec4 (offs[entry] - base, el u16 almacenado)
  C) offset absoluto dentro de Sec4 (offs[entry])
con strides 1/2/4 y header 0..N.
"""
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

CAP = ROOT / "memorysnapshots" / "sessions" / "framecap_20260408_201428"
FILES = {"Ash": "0004_0000.UNI", "Oswald": "0006_0001.UNI", "Shen": "0008_0002.UNI"}


def main():
    maps = json.loads((CAP / "runtime_maps.json").read_text())
    a2e = maps["act_to_sec4_entry"]

    for cname, fn in FILES.items():
        raw = (ROOT / "rom_samples" / "personajes" / fn).read_bytes()
        uni = UNIFile.parse(raw)
        s4 = uni.sections[4].data
        count = struct.unpack_from("<H", s4, 0)[0]
        base = 2 + count * 2
        offs = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]

        pairs = []
        for key, entries in a2e.items():
            c, a = key.split(":")
            if c == cname and len(entries) == 1:
                pairs.append((int(a), entries[0]))
        # targets en las 3 codificaciones
        enc = {
            "A_idx": {a: e for a, e in pairs},
            "B_rawoff": {a: offs[e] - base for a, e in pairs},
            "C_absoff": {a: offs[e] for a, e in pairs},
        }
        print(f"\n=== {cname}: {len(pairs)} pares act->entry ===")
        n = len(raw)
        # limitar la búsqueda a regiones plausibles (archivo < sec10 para
        # evitar 1.8MB de píxeles): header + secciones 1-9 + 17-20
        regions = [(0, uni.sections[10].offset)]
        for sid in (17, 18, 19, 20, 14, 16, 12):
            s = uni.sections.get(sid)
            if s:
                regions.append((s.offset, s.offset + s.size))

        found_any = False
        for ename, target in enc.items():
            items = list(target.items())
            need = len(items)
            for lo, hi in regions:
                for h in range(lo, min(hi, lo + 0x2000)):
                    for stride in (1, 2, 4):
                        hits8 = hits16 = 0
                        for a, v in items:
                            pos = h + a * stride
                            if pos + 2 > n or pos >= hi:
                                break
                            if raw[pos] == v:
                                hits8 += 1
                            if struct.unpack_from("<H", raw, pos)[0] == v:
                                hits16 += 1
                        else:
                            for kind, hh in (("u8", hits8), ("u16", hits16)):
                                if hh >= need * 0.9:
                                    sec = next((sid for sid, s in uni.sections.items()
                                                if s.offset <= h < s.offset + s.size), "hdr")
                                    print(f"  {ename} {kind} @file+0x{h:05X} (sec {sec}) "
                                          f"stride={stride}: {hh}/{need}")
                                    found_any = True
        if not found_any:
            print("  sin tabla directa en regiones escaneadas")


if __name__ == "__main__":
    main()
