#!/usr/bin/env python3
"""
hunt_animid_table.py — Busca la tabla animID -> frame inicial (Sec10) en el UNI.

Ground truth Oswald (de Sec4 bytecode limpio + framecap/anim_log):
  animID (arg de 0xA001 de la entrada act) -> primer animFrame observado.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

# animID -> startFrame (Oswald). De dump_sec4 + runtime:
OSWALD_M = {
    0: 0,     # act0 idle
    1: 33,    # act1 walk back
    2: 63,    # act2 walk fwd
    3: 76,    # act9
    21: 94,   # act5 (jump)
    68: 102,  # act47
    110: 193, # act90
    7: 235,   # act107 fase 1
}
ASH_M = {
    0: 0,     # act0
    1: 10,    # act1
    2: 22,    # act2
    # más abajo se agregan de forma programática si se desea
}


def hunt(uni, M, label):
    print(f"\n=== {label}: buscando tabla animID->startFrame ({len(M)} pares) ===")
    found = []
    for sid in sorted(uni.sections):
        if sid in (10, 11, 13, 15, 22):
            continue
        data = uni.sections[sid].data
        n = len(data)
        for hdr in range(0, min(128, n)):
            for esz in (1, 2, 3, 4, 6, 8):
                for fo in range(0, esz):
                    hits_le = hits_be = hits_8 = 0
                    total = 0
                    for aid, sf in M.items():
                        pos = hdr + aid * esz + fo
                        if pos + 2 > n:
                            continue
                        total += 1
                        if data[pos] == sf:
                            hits_8 += 1
                        if struct.unpack_from("<H", data, pos)[0] == sf:
                            hits_le += 1
                        if struct.unpack_from(">H", data, pos)[0] == sf:
                            hits_be += 1
                    if total < len(M):
                        continue
                    for kind, h in (("u8", hits_8), ("u16le", hits_le), ("u16be", hits_be)):
                        if h >= total * 0.85:
                            found.append((h, total, sid, hdr, esz, fo, kind))
    found.sort(reverse=True)
    for h, total, sid, hdr, esz, fo, kind in found[:15]:
        print(f"  Sec{sid:2d} hdr=0x{hdr:02X} esz={esz} fo={fo} {kind}: {h}/{total}")
    if not found:
        print("  ningún candidato directo")
    return found


def main():
    oswald = UNIFile.parse((ROOT / "rom_samples" / "personajes" / "0006_0001.UNI").read_bytes())
    hits = hunt(oswald, OSWALD_M, "Oswald")

    # Si hay candidato, validarlo con TODOS los animIDs imprimiendo la tabla
    if hits:
        h, total, sid, hdr, esz, fo, kind = hits[0]
        data = oswald.sections[sid].data
        print(f"\nTabla candidata Sec{sid} (hdr=0x{hdr:X}, esz={esz}, {kind}):")
        vals = []
        i = 0
        while True:
            pos = hdr + i * esz + fo
            if pos + 2 > len(data):
                break
            if kind == "u8":
                v = data[pos]
            elif kind == "u16le":
                v = struct.unpack_from("<H", data, pos)[0]
            else:
                v = struct.unpack_from(">H", data, pos)[0]
            vals.append(v)
            i += 1
            if i > 400:
                break
        print(f"  {len(vals)} entradas: {vals[:120]}")


if __name__ == "__main__":
    main()
