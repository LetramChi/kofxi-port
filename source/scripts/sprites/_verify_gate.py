#!/usr/bin/env python3
"""Verify bytes at the time-release gate location."""
import struct

DEC = "decrypted/ax3201p01.fmem1.dec"
BAK = "decrypted/ax3201p01.fmem1.dec.bak"

with open(DEC, "rb") as f, open(BAK, "rb") as b:
    print("=== Time-release gate area ===")
    for src, name in [(f, "DEC"), (b, "BAK")]:
        src.seek(0x071190)
        data = src.read(0x30)
        print(f"  {name}:")
        for i in range(0, len(data), 2):
            w = struct.unpack_from("<H", data, i)[0]
            off = 0x071190 + i
            label = ""
            if off == 0x07119C:
                label = "  <-- TARGET: mov.w @R0,R0 (unlock count)"
            elif off == 0x0711A6:
                label = "  <-- cmp/gt R3,R0"
            elif off == 0x0711A8:
                label = "  <-- bt (gate branch)"
            print(f"    0x{off:06X}: 0x{w:04X}{label}")

    print()
    print("=== Literal pool for function at 0x0AC764 ===")
    f.seek(0x0AC780)
    lit = struct.unpack_from("<I", f.read(4), 0)[0]
    print(f"  RAM address at 0x0AC780: 0x{lit:08X}")

    # Confirm the target word
    f.seek(0x07119C)
    target_word = struct.unpack_from("<H", f.read(2), 0)[0]
    b.seek(0x07119C)
    target_bak = struct.unpack_from("<H", b.read(2), 0)[0]
    print()
    print(f"  DEC @ 0x07119C: 0x{target_word:04X} (expect 0x6001 = mov.w @R0,R0)")
    print(f"  BAK @ 0x07119C: 0x{target_bak:04X}")
    print(f"  Patch: 0x6001 -> 0xE005 (mov #5,R0) for first 5 chars")
    print(f"  Patch: 0x6001 -> 0xE008 (mov #8,R0) for all 8 chars")
