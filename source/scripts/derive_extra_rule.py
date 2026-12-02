#!/usr/bin/env python3
"""
derive_extra_rule.py — Deriva la regla exacta del tamaño del bloque extra que
sigue a cada registro de 20 bytes en las animaciones de la Sección 10.

Método: segmentar usando la firma u16@+4 == 7 (sin filtro de duración),
medir el gap entre registros consecutivos y correlacionarlo con los campos
del registro anterior.
"""
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

FILES = ["0004_0000.UNI", "0006_0001.UNI", "0008_0002.UNI"]


def main():
    gap_by_key = defaultdict(Counter)
    examples = defaultdict(list)
    for fn in FILES:
        uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / fn).read_bytes())
        s10 = uni.sections[10].data
        table = [struct.unpack_from("<I", s10, i * 4)[0] for i in range(0x1004 // 4)]
        for k in range(0, 1024):
            off = table[k + 1]
            end = table[k + 2] if k + 2 < len(table) else len(s10)
            if end <= off or off < 0x1004:
                continue
            data = s10[off:end]
            # posiciones candidatas de registro: u16@+4==7 y byte+5==0
            starts = []
            pos = 0
            while pos + 20 <= len(data):
                if struct.unpack_from("<H", data, pos + 4)[0] == 7:
                    starts.append(pos)
                    pos += 20
                else:
                    pos += 2
            for i, st in enumerate(starts):
                nxt = starts[i + 1] if i + 1 < len(starts) else len(data)
                gap = nxt - (st + 20)
                if gap < 0 or gap > 64:
                    continue
                rec = data[st:st + 20]
                key = (rec[7], rec[8], rec[9],
                       struct.unpack_from("<H", rec, 10)[0],
                       struct.unpack_from("<H", rec, 18)[0])
                gap_by_key[key][gap] += 1
                if len(examples[key]) < 2 and gap > 0:
                    examples[key].append((fn, k, st, data[st + 20:st + 20 + gap].hex(" ")))

    # ¿El gap está determinado por la key?
    det = sum(1 for k, c in gap_by_key.items() if len(c) == 1)
    print(f"keys (hb,+8,+9,u16@10,xflags) -> gaps: {len(gap_by_key)} claves, "
          f"{det} deterministas")
    rows = sorted(gap_by_key.items(), key=lambda kv: -sum(kv[1].values()))
    print(f"\n{'hb':>3} {'+8':>3} {'+9':>3} {'u16@10':>6} {'xflags':>6} -> gaps")
    for key, gaps in rows[:40]:
        hb, b8, b9, w10, xf = key
        print(f"{hb:>3X} {b8:>3X} {b9:>3X} {w10:>6X} {xf:>6X} -> {dict(gaps)}")
    print("\nEjemplos de bloques extra:")
    for key, exs in list(examples.items())[:15]:
        for fn, k, st, hx in exs:
            print(f"  key={tuple(hex(x) for x in key)}: {hx}")


if __name__ == "__main__":
    main()
