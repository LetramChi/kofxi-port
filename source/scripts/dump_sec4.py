#!/usr/bin/env python3
"""
dump_sec4.py — Hexdump estructurado de entradas de la Sección 4 (scripts de
acción) para decodificar el bytecode. Offsets relativos al fin de la tabla.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402


def parse_entries(s4):
    count = struct.unpack_from("<H", s4, 0)[0]
    base = 2 + count * 2
    offs = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
    return count, offs


def dump_entry(s4, offs, idx, label=""):
    off = offs[idx]
    end = offs[idx + 1] if idx + 1 < len(offs) else len(s4)
    if end <= off:
        end = off + 64
    data = s4[off:end]
    print(f"\n--- entrada {idx} {label} @ +0x{off:04X} ({end - off} bytes) ---")
    for b in range(0, len(data), 16):
        chunk = data[b:b + 16]
        print(f"  +{off + b:04X}: " + " ".join(f"{x:02X}" for x in chunk))


def main(char="Oswald"):
    files = {"Oswald": "0006_0001.UNI", "Ash": "0004_0000.UNI"}
    uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / files[char]).read_bytes())
    s4 = uni.sections[4].data
    count, offs = parse_entries(s4)
    print(f"{char} Sec4: {len(s4)} bytes, count={count}")
    sizes = [(offs[i + 1] - offs[i]) if i + 1 < count else len(s4) - offs[i]
             for i in range(count)]
    print("tamaños:", sizes[:40], "...")

    for idx, label in [(0, "idle act0"), (1, "walk back act1"), (2, "walk fwd act2"),
                       (5, "act5 jump?"), (9, "act9"), (47, "act47"),
                       (90, "act90 special"), (107, "act107"), (87, "act87 bench")]:
        if idx < count:
            dump_entry(s4, offs, idx, label)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "Oswald")
