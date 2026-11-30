#!/usr/bin/env python3
"""dump_anim_raw.py — Volcado crudo de animaciones específicas de Sec10."""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

FILES = {"Ash": "0004_0000.UNI", "Oswald": "0006_0001.UNI", "Shen": "0008_0002.UNI"}


def main():
    targets = [("Shen", 147), ("Shen", 135), ("Oswald", 172), ("Oswald", 218)]
    for cname, k in targets:
        uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / FILES[cname]).read_bytes())
        s10 = uni.sections[10].data
        table = [struct.unpack_from("<I", s10, i * 4)[0] for i in range(0x1004 // 4)]
        off = table[k + 1]
        end = table[k + 2] if k + 2 < len(table) else len(s10)
        data = s10[off:min(end, off + 280)]
        print(f"\n=== {cname} anim {k} @ 0x{off:05X} ({end - off} bytes) ===")
        for b in range(0, len(data), 20):
            print(f"  +{b:04d}: " + " ".join(f"{x:02X}" for x in data[b:b + 20]))


if __name__ == "__main__":
    main()
