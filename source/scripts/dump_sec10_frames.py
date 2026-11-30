#!/usr/bin/env python3
"""
dump_sec10_frames.py — Volcado crudo de frames de la Sección 10 de Oswald y
búsqueda de los patrones de hitbox confirmados por runtime para fijar la
alineación real del header.

Runtime idle Oswald (anim_log): hitboxes (boxID=1, posY=96, h=12, w=12) y
(boxID=2, posY=46, h=46, w=24) -> patrones UNI esperados:
  01 30 00 0C 0C  (id=1, y=0x30=48 -> posY 96, x=0, h=12, w=12)
  02 17 00 2E 18  (id=2, y=0x17=23 -> posY 46, x=0, h=46, w=24)
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

PAT1 = bytes([0x01, 0x30, 0x00, 0x0C, 0x0C])
PAT2 = bytes([0x02, 0x17, 0x00, 0x2E, 0x18])


def main():
    uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / "0006_0001.UNI").read_bytes())
    s10 = uni.sections[10].data
    table = [struct.unpack_from("<I", s10, i * 4)[0] for i in range(256)]

    # Además: ¿la tabla continúa después de 0x400?
    ext = [struct.unpack_from("<I", s10, 0x400 + i * 4)[0] for i in range(16)]
    print("u32 en 0x400..0x440:", " ".join(f"{v:06X}" for v in ext))
    print(f"u32[255] = {table[255]:06X}")
    # monotonicidad de TODO el rango 0..0x100C
    full = [struct.unpack_from("<I", s10, i * 4)[0] for i in range(0x100C // 4)]
    mono = sum(1 for i in range(1, len(full)) if full[i] >= full[i - 1])
    print(f"monotonia 0..0x100C: {mono}/{len(full) - 1}; "
          f"max={max(full):06X} size=0x{len(s10):06X}")

    for af in (0, 1, 2, 3, 4, 5, 33, 34):
        off = table[af]
        end = table[af + 1] if af + 1 < 256 else off + 96
        size = end - off
        data = s10[off:off + min(size, 96)]
        print(f"\n--- animFrame {af} @ 0x{off:05X} (size {size}) ---")
        for b in range(0, len(data), 16):
            print(f"  +{b:03d}: " + " ".join(f"{x:02X}" for x in data[b:b + 16]))
        for name, pat in (("PAT1", PAT1), ("PAT2", PAT2)):
            idx = s10.find(pat, off, off + size)
            while idx >= 0:
                print(f"  {name} en offset relativo +{idx - off}")
                idx = s10.find(pat, idx + 1, off + size)


if __name__ == "__main__":
    main()
