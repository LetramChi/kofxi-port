#!/usr/bin/env python3
"""
probe_sec19_animids.py — Decodifica la Sección 19 (tabla actionID -> registro)
y busca la tabla animID -> frame inicial de Sección 10.

Modelo confirmado por framecap:
  animDataPtr = sec19_base + 0x10 + u16[sec19 + 0x12 + actionID*2]

El registro apuntado contiene bytes animID. Ground truth de frames iniciales
por acción desde el framecap (Oswald y Ash).
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

# actionID -> (offset de registro observado en framecap, frame inicial observado)
OSWALD_GT = {
    0: (0x0212, 0), 1: (0x0214, 33), 2: (0x0216, 63), 4: (0x021A, 89),
    5: (0x021C, 94), 6: (0x021E, 92), 9: (0x0223, 76), 12: (0x0229, 78),
    15: (0x022F, 78), 18: (0x0235, 78), 21: (0x023B, 78), 24: (0x0241, 86),
    29: (0x024A, 76), 30: (0x024C, 116), 37: (0x025A, 98), 47: (0x026E, 102),
    90: (0x02C5, 193), 93: (0x02CE, 211), 94: (0x02D1, 216), 107: (0x0306, 235),
    119: (0x0342, 235), 131: (0x037E, 235), 143: (0x03BA, 235),
}
ASH_GT = {
    0: (0x0212, 0), 1: (0x0214, 10), 2: (0x0216, 22), 4: (0x021A, 59),
    5: (0x021C, 64), 8: (0x0221, 30), 9: (0x0223, 30), 18: (0x0235, 32),
    29: (0x024A, 30), 30: (0x024C, 98), 64: (0x0290, 37), 65: (0x0292, 31),
    85: (0x02BA, 30), 86: (0x02BC, 33), 87: (0x02BE, 162), 90: (0x02C3, 197),
    93: (0x02CA, 219), 94: (0x02CC, 224), 100: (0x02DE, 38), 131: (0x0379, 239),
    186: (0x0417, 79), 188: (0x041D, 0),
}

CHARS = {
    "Oswald": ("0006_0001.UNI", OSWALD_GT),
    "Ash": ("0004_0000.UNI", ASH_GT),
}


def hexd(data, start, n=32):
    return " ".join(f"{b:02X}" for b in data[start:start + n])


def main():
    for cname, (fname, gt) in CHARS.items():
        uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / fname).read_bytes())
        s19 = uni.sections[19].data
        print(f"\n{'='*70}\n{cname}: Sec19 {len(s19)} bytes")
        base_off = struct.unpack_from("<H", s19, 0)[0]
        val2 = struct.unpack_from("<H", s19, 2)[0]
        cnt = struct.unpack_from("<H", s19, base_off)[0]
        print(f"  header: table_base=0x{base_off:X} u16@2=0x{val2:X} u16@base=0x{cnt:X}")

        # Verificar fórmula tabla: ptr_off = 0x10 + u16[0x12 + act*2]
        print("  Verificación tabla actionID->registro + animIDs del registro:")
        ok = 0
        animid_to_start = {}
        for act, (exp_off, start_frame) in sorted(gt.items()):
            toff = base_off + 2 + act * 2
            tval = struct.unpack_from("<H", s19, toff)[0]
            roff = base_off + tval
            mark = "OK" if roff == exp_off else f"-- (esperado 0x{exp_off:04X})"
            # leer registro hasta 0xFF o 12 bytes
            rec = []
            i = roff
            while i < len(s19) and len(rec) < 12:
                b = s19[i]
                rec.append(b)
                if b == 0xFF:
                    break
                i += 1
            if roff == exp_off:
                ok += 1
                first = rec[0]
                if first != 0xFF:
                    animid_to_start[first] = start_frame
            print(f"    act={act:3d} table=0x{tval:04X} -> reg 0x{roff:04X} {mark} "
                  f"bytes=[{' '.join(f'{b:02X}' for b in rec)}] startFrame={start_frame}")
        print(f"  Fórmula correcta en {ok}/{len(gt)}")

        # Buscar tabla animID -> startFrame en todas las secciones
        print(f"\n  Ground truth animID->startFrame: "
              f"{ {k: v for k, v in sorted(animid_to_start.items())} }")
        best = []
        for sid in sorted(uni.sections):
            if sid in (10, 11, 13, 15, 22):
                continue
            data = uni.sections[sid].data
            for hdr in range(0, 33):
                for esz in (1, 2, 4, 6, 8):
                    for fo in range(0, min(esz, 4)):
                        hits = 0
                        total = 0
                        for aid, sf in animid_to_start.items():
                            pos = hdr + aid * esz + fo
                            if pos + 2 > len(data):
                                continue
                            total += 1
                            v8 = data[pos]
                            v16 = struct.unpack_from("<H", data, pos)[0]
                            if v8 == sf or v16 == sf:
                                hits += 1
                        if total >= len(animid_to_start) - 2 and hits >= total * 0.7:
                            best.append((hits, total, sid, hdr, esz, fo))
        best.sort(reverse=True)
        for hits, total, sid, hdr, esz, fo in best[:10]:
            print(f"  CANDIDATO Sec{sid} hdr={hdr} esz={esz} field_off={fo}: {hits}/{total}")
        if not best:
            print("  (sin candidatos de tabla directa)")


if __name__ == "__main__":
    main()
