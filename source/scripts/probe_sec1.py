#!/usr/bin/env python3
"""
probe_sec1.py — ¿Es la Sección 1 la tabla animID -> frame inicial de Sec10?

Ground truth (Oswald, anim_log): action -> rango de animFrames + args 0xA001
de la Sección 4 (action -> animID). Si Sec1[animID] contiene el frame inicial
del rango observado, hipótesis confirmada.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

OSWALD_UNI = ROOT / "rom_samples" / "personajes" / "0006_0001.UNI"

# action -> (animIDs extraídos de Sec4 via 0xA001, rango runtime de animFrames)
GROUND_TRUTH = {
    0:   ([0], (0, 5)),       # idle (también 25)
    1:   ([1], (33, 35)),
    2:   ([2], (63, 68)),
    9:   ([3], (76, 77)),
    12:  ([9, 10], (78, 82)),
    5:   ([21], (94, 94)),
    24:  ([22], (86, 86)),
    43:  ([45, 46, 47], (109, 109)),
    45:  ([51, 52, 53], (112, 112)),
    47:  ([68], (102, 104)),
    48:  ([64, 65], (105, 105)),
    49:  ([66], (105, 105)),
    53:  ([70], (105, 112)),
    54:  ([73], (113, 115)),
    90:  ([110], (193, 197)),
    93:  ([113], (211, 215)),
    95:  ([115], (224, 234)),
    107: ([7, 8], (235, 242)),
}


def main():
    uni = UNIFile.parse(OSWALD_UNI.read_bytes())
    s1 = uni.sections[1].data
    print(f"Sección 1: {len(s1)} bytes")
    print("Primeros 64 bytes:")
    for base in range(0, 64, 16):
        print(f"  +{base:04X}: " + " ".join(f"{b:02X}" for b in s1[base:base + 16]))

    # Probar interpretaciones: tabla de entradas de 2 y 4 bytes con/sin header
    for hdr in (0, 2, 4, 8):
        for esz in (2, 4):
            n = (len(s1) - hdr) // esz
            ok = 0
            total = 0
            rows = []
            for act, (anim_ids, (lo, hi)) in GROUND_TRUTH.items():
                for aid in anim_ids:
                    if aid >= n:
                        continue
                    total += 1
                    val = struct.unpack_from("<H", s1, hdr + aid * esz)[0]
                    hit = lo <= val <= hi
                    if hit:
                        ok += 1
                    rows.append((act, aid, val, lo, hi, hit))
            if ok > total * 0.5:
                print(f"\n*** MATCH header={hdr} entry_size={esz}: {ok}/{total}")
                for act, aid, val, lo, hi, hit in sorted(rows):
                    print(f"   act={act:3d} animID={aid:3d} Sec1[{aid}]={val:5d} "
                          f"esperado {lo}-{hi} {'OK' if hit else '--'}")
            else:
                print(f"header={hdr} esz={esz}: {ok}/{total}")


if __name__ == "__main__":
    main()
