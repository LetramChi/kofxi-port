#!/usr/bin/env python3
"""
hunt_animid_indirect.py — Prueba el esquema de tabla indirecta (estilo Sec19:
u16 base @0, offsets u16 @ base+2+id*2 relativos a base) para encontrar dónde
vive el dato animID -> frame inicial de Sec10.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

OSWALD_M = {0: 0, 1: 33, 2: 63, 3: 76, 21: 94, 68: 102, 110: 193, 7: 235}


def try_indirect(data, M, base_mode, rel):
    """base_mode: 'u16@0' o valor fijo. rel: offsets relativos a base o absolutos."""
    if len(data) < 4:
        return None
    base = struct.unpack_from("<H", data, 0)[0] if base_mode == "u16@0" else base_mode
    if base >= len(data):
        return None
    results = {}
    for aid, sf in M.items():
        toff = base + 2 + aid * 2
        if toff + 2 > len(data):
            return None
        v = struct.unpack_from("<H", data, toff)[0]
        roff = (base + v) if rel else v
        if roff + 4 > len(data):
            return None
        rec = data[roff:roff + 16]
        results[aid] = (roff, rec, sf)
    return results


def score(results):
    """¿startFrame aparece en los primeros bytes del registro (u8 o u16)?"""
    pos_hits = {}
    for k in range(0, 8):
        h8 = sum(1 for aid, (ro, rec, sf) in results.items()
                 if k < len(rec) and rec[k] == sf)
        h16 = sum(1 for aid, (ro, rec, sf) in results.items()
                  if k + 2 <= len(rec) and struct.unpack_from("<H", rec, k)[0] == sf)
        pos_hits[(k, "u8")] = h8
        pos_hits[(k, "u16")] = h16
    return pos_hits


def main():
    uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / "0006_0001.UNI").read_bytes())
    n = len(OSWALD_M)
    for sid in sorted(uni.sections):
        if sid in (10, 11, 13, 15, 22):
            continue
        data = uni.sections[sid].data
        for base_mode in ("u16@0", 0, 2, 4):
            for rel in (True, False):
                res = try_indirect(data, OSWALD_M, base_mode, rel)
                if not res:
                    continue
                hits = score(res)
                best = max(hits.items(), key=lambda kv: kv[1])
                if best[1] >= n * 0.75:
                    print(f"Sec{sid} base={base_mode} rel={rel} -> "
                          f"campo {best[0]}: {best[1]}/{n}")
                    for aid, (ro, rec, sf) in sorted(res.items()):
                        print(f"   animID={aid:3d} reg@0x{ro:04X} sf={sf:3d} "
                              f"bytes={' '.join(f'{b:02X}' for b in rec)}")


if __name__ == "__main__":
    main()
