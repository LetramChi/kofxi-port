#!/usr/bin/env python3
"""Verify original bytes at new patch locations."""
import struct

for fname, label in [('decrypted/ax3201p01.fmem1.dec.bak', 'BAK'), 
                      ('decrypted/ax3201p01.fmem1.dec', 'DEC')]:
    with open(fname, 'rb') as f:
        data = f.read()
    
    print(f"=== {label} ({fname}) ===")
    for name, off in [('Validation 0x06C954', 0x06C954),
                      ('Validation 0x06C956', 0x06C956),
                      ('Validation 0x06C958', 0x06C958),
                      ('Avail     0x06EF94', 0x06EF94),
                      ('Avail     0x06EF96', 0x06EF96),
                      ('Avail     0x06EF98', 0x06EF98)]:
        w = struct.unpack_from('<H', data, off)[0]
        print(f"  {name}: 0x{w:04X}")
    
    # Check old broken patches
    old_bt_offsets = [0x06B0B8, 0x06B0C4, 0x06B0D0, 0x06B0DC, 
                      0x06B0E8, 0x06B0F6, 0x06B104, 0x06B124,
                      0x06C788, 0x06C794, 0x06C7A0, 0x06C7AC, 
                      0x06C7B8, 0x06C7C6, 0x06C7D4, 0x06C7F4]
    nop_count = sum(1 for off in old_bt_offsets 
                    if struct.unpack_from('<H', data, off)[0] == 0x0009)
    print(f"  Old bt->nop patches: {nop_count}/{len(old_bt_offsets)}")
    print()
