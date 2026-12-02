#!/usr/bin/env python3
"""Examine PS character data table and related structures."""
import struct

FILE = "decrypted/ax3201p01.fmem1.dec"

with open(FILE, "rb") as f:
    # Data table at 0x8C12A560 = file offset 0x11A660
    off = 0x11A660
    f.seek(off)
    data = f.read(128)
    print(f"=== Data at 0x{off:06X} (SH4: 0x8C12A560) ===")
    for i in range(0, min(128, len(data)), 16):
        hex_str = " ".join(f"{b:02X}" for b in data[i:i+16])
        print(f"  0x{off+i:06X}: {hex_str}")
    
    print()
    print("As 16-bit words (LE):")
    for i in range(0, min(64, len(data)), 2):
        w = struct.unpack_from("<H", data, i)[0]
        print(f"  [{i//2:2d}] 0x{off+i:06X}: 0x{w:04X} ({w})")

    # Data at 0x8C110F80 (loaded at 0x07123A in the sub-function)
    # File offset = 0x8C110F80 - 0x8C00FF00 = 0x101080
    off2 = 0x101080
    f.seek(off2)
    data2 = f.read(128)
    print(f"\n=== Data at 0x{off2:06X} (SH4: 0x8C110F80) ===")
    for i in range(0, min(128, len(data2)), 16):
        hex_str = " ".join(f"{b:02X}" for b in data2[i:i+16])
        print(f"  0x{off2+i:06X}: {hex_str}")
    print("As 16-bit words (LE):")
    for i in range(0, min(128, len(data2)), 2):
        w = struct.unpack_from("<H", data2, i)[0]
        print(f"  [{i//2:2d}] 0x{off2+i:06X}: 0x{w:04X} ({w})")

    # Check the function at 0x8C0BC664 (file offset 0x0AC764)
    # This is called to get character slot data for PS chars
    off3 = 0x0AC764
    f.seek(off3)
    func_data = f.read(64)
    print(f"\n=== Function at 0x{off3:06X} (SH4: 0x8C0BC664) ===")
    for i in range(0, len(func_data), 2):
        w = struct.unpack_from("<H", func_data, i)[0]
        print(f"  0x{off3+i*1:06X}: {w:04X}")
        if i > 0 and w == 0x000B:  # rts
            break
