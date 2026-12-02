#!/usr/bin/env python3
"""Deep analysis of TD6 vs working TDs - examine bitmask, tile placement, header bytes."""
import struct, sys
sys.path.insert(0, ".")
from pal_uni_parser import *

char = load_character("fs_extracted/0003_0000.PAL", "fs_extracted/0004_0000.UNI")
uni = char.uni_file
sec22 = uni.sections[22].data

# Compare working TDs (0-5) and broken (6, 25, 32, 33)
check_tds = [0, 1, 2, 3, 4, 5, 6, 25, 32, 33, 40, 42, 43, 46, 49]

for idx in check_tds:
    td = uni.tile_descriptors[idx]
    print(f"\n{'='*60}")
    print(f"TD{idx}: fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} "
          f"wu={td.width_units} hu={td.height_units} flags={td.flags:#010x}")
    print(f"  Header ({len(td.header)} bytes): {td.header[:32].hex()}")
    print(f"  TileRefs ({len(td.tile_refs)} bytes)")
    
    # Parse bitmask
    use_u32 = (td.format_byte1 == 0x07)
    bitmask = []
    for j in range(td.width_units):
        if use_u32:
            off = 8 + j * 4
            val = struct.unpack_from("<I", td.header, off)[0] if off + 4 <= len(td.header) else 0
        else:
            off = 8 + j * 2
            val = struct.unpack_from("<H", td.header, off)[0] if off + 2 <= len(td.header) else 0
        bitmask.append(val)
    
    total_bits = sum(bin(m).count('1') for m in bitmask)
    print(f"  Bitmask ({len(bitmask)} cols): total bits={total_bits}")
    for j, m in enumerate(bitmask):
        active_rows = [r for r in range(td.height_units) if m & (1 << r)]
        print(f"    Col {j:2d}: mask={m:#06x} active_rows={active_rows}")
    
    refs = get_tile_refs(td)
    print(f"  Refs count={len(refs)}, expected={total_bits}")
    if len(refs) != total_bits:
        print(f"  *** MISMATCH! refs={len(refs)} vs bits={total_bits} ***")
    if refs:
        print(f"  Refs range: [{min(refs)}, {max(refs)}]")
        # Show first/last few
        if len(refs) <= 20:
            print(f"  Refs: {refs}")
        else:
            print(f"  Refs[:10]: {refs[:10]}")
            print(f"  Refs[-5:]: {refs[-5:]}")

# Show full raw header bytes for TD0 vs TD6
print(f"\n{'='*60}")
print("Full header comparison TD0 vs TD6:")
for idx in [0, 6]:
    td = uni.tile_descriptors[idx]
    print(f"\nTD{idx} full header hex ({len(td.header)} bytes):")
    for i in range(0, len(td.header), 16):
        chunk = td.header[i:i+16]
        hex_str = ' '.join(f'{b:02x}' for b in chunk)
        print(f"  +{i:3d}: {hex_str}")
    print(f"TD{idx} tile_refs first 32 bytes:")
    chunk = td.tile_refs[:32]
    hex_str = ' '.join(f'{b:02x}' for b in chunk)
    print(f"        {hex_str}")

# Check if TD6 refs actually make sense as tile indices
print(f"\n{'='*60}")
print("TD6 detailed ref analysis:")
td6 = uni.tile_descriptors[6]
refs6 = get_tile_refs(td6)
max_tile = len(sec22) // 32
print(f"Max valid tile index: {max_tile}")
invalid = [r for r in refs6 if r >= max_tile]
if invalid:
    print(f"Invalid refs (>= {max_tile}): {invalid}")
else:
    print(f"All {len(refs6)} refs are valid tile indices")

# Show refs mapped to grid positions
print(f"\nTD6 tile placement (col, row) -> ref:")
ref_idx = 0
bitmask6 = []
for j in range(td6.width_units):
    off = 8 + j * 2
    val = struct.unpack_from("<H", td6.header, off)[0] if off + 2 <= len(td6.header) else 0
    bitmask6.append(val)

for col in range(td6.width_units):
    mask = bitmask6[col]
    for row in range(td6.height_units):
        if mask & (1 << row):
            if ref_idx < len(refs6):
                print(f"  ({col},{row}) -> tile {refs6[ref_idx]}")
                ref_idx += 1

print(f"\n{'='*60}")
print("TD0 tile placement (col, row) -> ref:")
td0 = uni.tile_descriptors[0]
refs0 = get_tile_refs(td0)
bitmask0 = []
for j in range(td0.width_units):
    off = 8 + j * 2
    val = struct.unpack_from("<H", td0.header, off)[0] if off + 2 <= len(td0.header) else 0
    bitmask0.append(val)

ref_idx = 0
for col in range(td0.width_units):
    mask = bitmask0[col]
    for row in range(td0.height_units):
        if mask & (1 << row):
            if ref_idx < len(refs0):
                print(f"  ({col},{row}) -> tile {refs0[ref_idx]}")
                ref_idx += 1
