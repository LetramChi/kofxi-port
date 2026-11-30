#!/usr/bin/env python3
"""Test fmt0 as palette group selector and investigate character TD issues."""
import struct, os
from pal_uni_parser import load_character, render_sprite, get_tile_refs
from PIL import Image
import numpy as np

os.makedirs('/tmp/kofxi_test', exist_ok=True)

# Ash
ash = load_character('fs_extracted/0003_0000.PAL', 'fs_extracted/0004_0000.UNI', 0x00)
ash_uni = ash.uni_file
ash_s22 = ash_uni.sections[22]

# Test 1: Does fmt0 map directly to palette index, or to group * 16?
print("=== Palette mapping test ===")
# Render TD380 (fmt0=8, user says pal 8 looks right)
td380 = ash_uni.tile_descriptors[380]
print(f"TD380: fmt0={td380.format_byte0}")

# User says "palette 8" - does that mean index 8 in the flat 192 array?
# Or palette group 8 (indices 128-143)?
# With 192 = 12 * 16: fmt0 selects one of 12 groups? But fmt0 values go 0,4,8,9,10
# With 192 = 16 * 12: fmt0 selects one of 16 base palettes? 
# Each "palette" group would then be fmt0 * 12 or fmt0 * something
#
# User said "16 palettes per palette" - so there are 12 base groups, each with 16 sub-palettes?
# 192 / 16 = 12 base groups
# Or there are 16 base groups each with 12 sub-palettes?
# 192 / 12 = 16 base groups

# Let's check by rendering with different palette indices and see which matches user's description
# User says TD380 with palette 8 looks good
# Let's render with pal 8, pal 128 (= 8*16), and pal 96 (= 8*12)
for pi in [8, 96, 128]:
    img = render_sprite(td380, ash_s22.data, ash.pal_file.palettes[pi])
    if img:
        img.save(f'/tmp/kofxi_test/ash_td380_pal{pi}.png')
        print(f"  Saved TD380 with palette {pi}")

# Test 2: Compare palette colors between groups
# Check if palette 0 and palette 8 share structure (same layout, different colors)
print("\n=== Palette color comparison ===")
for pi in [0, 1, 8, 12, 16, 128]:
    pal = ash.pal_file.palettes[pi]
    colors = pal.to_rgba()
    non_zero = sum(1 for c in colors if c[3] > 0)
    print(f"  Palette {pi:3d}: {non_zero} non-transparent colors, first 4 opaque: {[c for c in colors if c[3]>0][:4]}")

# Test 3: The actual format of 192 palettes - are they 12 groups of 16 sub-palettes?
# If so, palette[n * 16] through palette[n * 16 + 15] would be recolors
# And fmt0 maps to which group (0-11)
print("\n=== Palette group structure (first colors of each group) ===")
# Try 16 groups of 12
print("Layout A: 16 groups × 12 sub-palettes (group = fmt0)")
for g in range(16):
    base = g * 12
    if base < len(ash.pal_file.palettes):
        pal = ash.pal_file.palettes[base]
        c1 = pal.colors_raw[1] if len(pal.colors_raw) > 1 else 0
        print(f"  Group {g:2d} (base palette {base:3d}): color[1]={c1:#06x}")

print("\nLayout B: 12 groups × 16 sub-palettes")
for g in range(12):
    base = g * 16
    if base < len(ash.pal_file.palettes):
        pal = ash.pal_file.palettes[base]
        c1 = pal.colors_raw[1] if len(pal.colors_raw) > 1 else 0
        print(f"  Group {g:2d} (base palette {base:3d}): color[1]={c1:#06x}")

# Test 4: Are the sub-palettes within a group similar (recolors)?
# Check variance within group 0 (palettes 0-15 if 12 groups) vs (0-11 if 16 groups)
print("\n=== Sub-palette similarity ===")
def pal_distance(p1, p2):
    """Compare two palettes by counting matching colors."""
    matches = sum(1 for a, b in zip(p1.colors_raw, p2.colors_raw) if a == b)
    return matches

print("12 groups × 16 sub-pals: group 0 internal similarity")
base_pal = ash.pal_file.palettes[0]
for i in range(16):
    p = ash.pal_file.palettes[i]
    d = pal_distance(base_pal, p)
    print(f"  pal[0] vs pal[{i:2d}]: {d}/16 matching colors")

print("\n16 groups × 12 sub-pals: group 0 internal similarity")
for i in range(12):
    p = ash.pal_file.palettes[i]
    d = pal_distance(base_pal, p)
    print(f"  pal[0] vs pal[{i:2d}]: {d}/16 matching colors")

# Test 5: Check if "palette 8" means group 8 (starting at index 8*16=128 or 8*12=96)
# Render Ash TD308 with various palettes
print("\n=== TD308 rendering test ===")
td308 = ash_uni.tile_descriptors[308]
for pi in [0, 8, 96, 128]:
    img = render_sprite(td308, ash_s22.data, ash.pal_file.palettes[pi])
    if img:
        img.save(f'/tmp/kofxi_test/ash_td308_pal{pi}.png')
        print(f"  Saved TD308 with palette {pi}")
