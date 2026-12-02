#!/usr/bin/env python3
"""Investigate fmt0 as palette sub-index and analyze palette structure."""
import struct
from pal_uni_parser import load_character, render_sprite, get_tile_refs

# Ash
ash = load_character('fs_extracted/0003_0000.PAL', 'fs_extracted/0004_0000.UNI', 0x00)
ash_uni = ash.uni_file
ash_s22 = ash_uni.sections[22]

# 192 palettes of 16 colors = 12 groups of 16 palettes?
# or 16 groups of 12 palettes?
print("=== PALETTE STRUCTURE ===")
print(f"Total palettes: {len(ash.pal_file.palettes)}")
print(f"Colors per palette: {len(ash.pal_file.palettes[0].colors_raw)}")
print(f"192 = 16 * 12 = 12 * 16")

# Check if palette group 0 (pal 0-15) has same structure as group 8 (pal 128-143)
# The user says Ash projectiles (fmt0=8) should use "palette 8"
# With 192 palettes of 16 colors, palette 8 would be the 9th sub-palette

# fmt0 distribution across all TDs
print("\n=== fmt0 distribution (Ash) ===")
fmt0_map = {}
for td in ash_uni.tile_descriptors:
    f = td.format_byte0
    fmt0_map.setdefault(f, []).append(td.index)
for f, indices in sorted(fmt0_map.items()):
    print(f"  fmt0={f:#04x}: {len(indices)} TDs (first 5: {indices[:5]})")

print("\n=== fmt0 distribution (Athena) ===")
ath = load_character('fs_extracted/0009_0003.PAL', 'fs_extracted/0010_0003.UNI', 0x00)
ath_uni = ath.uni_file
fmt0_map_ath = {}
for td in ath_uni.tile_descriptors:
    f = td.format_byte0
    fmt0_map_ath.setdefault(f, []).append(td.index)
for f, indices in sorted(fmt0_map_ath.items()):
    print(f"  fmt0={f:#04x}: {len(indices)} TDs (first 5: {indices[:5]})")

# Now check: user says TD308 (fmt0=8) should use palette 8
# Let's see if rendering TD308 with palette 8 looks different
# What does "palette 8" mean? Palette index 8 in the 192 array?
# Or palette group 8 (pal 8*16 to 8*16+15)?

# Let's render TD380 (user says looks good with pal 8) with different palettes
td380 = ash_uni.tile_descriptors[380]
print(f"\n=== TD380 analysis ===")
print(f"fmt0={td380.format_byte0}, fmt1={td380.format_byte1:#04x}")
print(f"Rendering with palette 0 vs palette 8:")

for pi in [0, 8, 128]:
    if pi < len(ash.pal_file.palettes):
        img = render_sprite(td380, ash_s22.data, ash.pal_file.palettes[pi])
        if img:
            img.save(f'/tmp/kofxi_test/ash_td380_pal{pi}.png')
            print(f"  Palette {pi}: saved ({img.width}x{img.height})")

# Check if fmt0 * 16 maps to palette group index
# User says fmt0=8 -> palette 8, so maybe palette index = fmt0?
# Or is it fmt0 * 12? 
# 192 palettes / 16 (colors per pal) = 12 groups if each group has 16 sub-palettes
# But palettes are already separate (16 colors each), so 192 individual palettes

# User says "there are 16 palettes per palette" - meaning the 192 palettes
# are organized as 12 groups of 16? Or is there some other grouping?

# Let's check what the reference tool uses - in the sprite_viewer, how is palette selected?
print("\n=== Checking sprite_viewer palette logic ===")

# Let's examine section 11 header more carefully for palette info
# Maybe flags field or other bytes encode palette index
print("\n=== Full header analysis for key TDs ===")
for ti in [0, 6, 308, 315, 380]:
    td = ash_uni.tile_descriptors[ti]
    hdr = td.header
    print(f"TD[{ti}] fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} "
          f"wu={td.width_units} hu={td.height_units} flags={td.flags:#010x}")
    print(f"  Full header ({len(hdr)} bytes): {hdr.hex()}")
    print(f"  tile_refs ({len(td.tile_refs)} bytes): {td.tile_refs[:20].hex()}...")
