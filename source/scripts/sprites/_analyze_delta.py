#!/usr/bin/env python3
"""Investigate diff/delta frame rendering for fmt=0x08/0x0A.
These formats reference tiles that may need to be composited on top of a base frame.
The 0x0A format uses byte refs which appear to be offsets/deltas from base tiles.
The 0x08 format uses u16 refs which are absolute tile indices.
"""
import struct
from pal_uni_parser import load_character, render_sprite, get_tile_refs, decode_tile_8x8

ash = load_character('fs_extracted/0003_0000.PAL', 'fs_extracted/0004_0000.UNI', 0x00)
uni = ash.uni_file
s22 = uni.sections[22]

# TD0 is the base frame (fmt1=0x01, flags=1 = base tile index)
td0 = uni.tile_descriptors[0]
refs0 = get_tile_refs(td0)
print(f"TD[0] (base): fmt1=0x01, {len(refs0)} tiles, refs[0..4]={refs0[:5]}, flags={td0.flags:#x}")

# TD6 (fmt1=0x0A, flags=0x100): byte refs
td6 = uni.tile_descriptors[6]
refs6 = get_tile_refs(td6)
print(f"\nTD[6] (0x0A): {len(refs6)} tiles, refs[0..9]={refs6[:10]}, flags={td6.flags:#x}")
print(f"  tile_refs bytes: {td6.tile_refs[:20].hex()}")

# For 0x0A: refs are byte values. Are they:
# a) absolute 8-bit tile indices (0-255)?
# b) delta from base frame tile index?
# c) index into a lookup table?

# Check: what does flags=0x100 mean for TD6?
# flags=0x100 = 256 decimal. Is it a base tile offset?
# TD0 base tiles start at 1, and there are 64 of them (tiles 1-64)
# So a next batch could start at 65 onwards

# Let's look at TD1-TD10 to understand the pattern
print("\n=== First 15 TDs ===")
for i in range(15):
    td = uni.tile_descriptors[i]
    refs = get_tile_refs(td)
    print(f"  TD[{i:3d}] fmt1={td.format_byte1:#04x} flags={td.flags:#010x} "
          f"wu={td.width_units:2d} hu={td.height_units:2d} refs={len(refs)} "
          f"first3={refs[:3]}")

# For fmt=0x0A byte refs: the values seem small (0-255). 
# Could they be offsets relative to the base frame's tiles?
# TD0 base tiles: [1, 2, 3, ..., 64]
# If TD6 ref byte = 0x76 = 118, that's already > 64, so not a simple offset

# Check actual ref values
print(f"\nTD6 ref range: min={min(refs6)}, max={max(refs6)}")
print(f"TD6 refs: {refs6}")

# For fmt=0x08 u16 refs: these should be absolute tile indices
td25 = uni.tile_descriptors[25]
refs25 = get_tile_refs(td25)
print(f"\nTD[25] (0x08): {len(refs25)} tiles, refs[0..9]={refs25[:10]}")
print(f"  ref range: min={min(refs25)}, max={max(refs25)}")

# How about the bitmask? Maybe the problem is tile placement
# TD0 bitmask vs TD6 bitmask
print("\n=== Bitmask comparison TD0 vs TD6 ===")
for ti in [0, 6, 25]:
    td = uni.tile_descriptors[ti]
    wu = td.width_units
    hu = td.height_units
    bitmask_size = 4 if td.format_byte1 == 0x07 else 2
    masks = []
    for j in range(wu):
        off = 8 + j * bitmask_size
        if bitmask_size == 4 and off + 4 <= len(td.header):
            masks.append(struct.unpack_from("<I", td.header, off)[0])
        elif bitmask_size == 2 and off + 2 <= len(td.header):
            masks.append(struct.unpack_from("<H", td.header, off)[0])
    total_bits = sum(bin(m).count('1') for m in masks)
    print(f"  TD[{ti}] wu={wu} hu={hu} bitmask={[f'{m:04x}' for m in masks]} total_bits={total_bits} refs={len(get_tile_refs(td))}")

# Check if there's a base/overlay relationship:
# TD0 sets up the initial frame with all tiles
# TDs after TD0 might only update some tiles (different bitmask = different positions)
# The question is: do we need to start from TD0 and overlay?

# Let's check which grid positions TD6 covers but TD0 doesn't, and vice versa
print("\n=== Grid position comparison TD0 vs TD6 ===")
for ti in [0, 6]:
    td = uni.tile_descriptors[ti]
    wu, hu = td.width_units, td.height_units
    bitmask_size = 4 if td.format_byte1 == 0x07 else 2
    masks = []
    for j in range(wu):
        off = 8 + j * bitmask_size
        if bitmask_size == 2 and off + 2 <= len(td.header):
            masks.append(struct.unpack_from("<H", td.header, off)[0])
        else:
            masks.append(0)
    positions = set()
    for col in range(wu):
        for row in range(hu):
            if col < len(masks) and masks[col] & (1 << row):
                positions.add((col, row))
    print(f"  TD[{ti}]: {len(positions)} tiles at {sorted(positions)[:10]}...")
    if ti == 0:
        pos0 = positions
    elif ti == 6:
        pos6 = positions
        common = pos0 & pos6
        only0 = pos0 - pos6
        only6 = pos6 - pos0
        print(f"  Common: {len(common)}, Only TD0: {len(only0)}, Only TD6: {len(only6)}")

# Investigation: does render need to composite TD6 ON TOP of TD0?
# This would explain why partial frames look wrong when rendered standalone
print("\n=== Composite test: TD0 base + TD6 overlay ===")
from PIL import Image
import numpy as np

# Render TD0 as base
base_img = render_sprite(td0, s22.data, ash.pal_file.palettes[0])
# Render TD6 overlay
td6_img = render_sprite(td6, s22.data, ash.pal_file.palettes[0])

if base_img and td6_img:
    # Composite: start with base, paste overlay on top
    result = base_img.copy()
    # Only paste non-transparent pixels from td6
    if result.size == td6_img.size:
        r_arr = np.array(result)
        o_arr = np.array(td6_img)
        mask = o_arr[:,:,3] > 0
        r_arr[mask] = o_arr[mask]
        result = Image.fromarray(r_arr)
        result.save('/tmp/kofxi_test/ash_td6_composite.png')
        print(f"  Composite saved: {result.width}x{result.height}")
    else:
        print(f"  Size mismatch: base={base_img.size}, overlay={td6_img.size}")

# Also try for TD25 (different dimensions from TD0)
td25_img = render_sprite(td25, s22.data, ash.pal_file.palettes[0])
if base_img and td25_img:
    print(f"  TD0={base_img.size}, TD25={td25_img.size}")
