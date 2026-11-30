#!/usr/bin/env python3
"""Analyze failing TDs reported by user."""
import struct
from pal_uni_parser import load_character, render_sprite, get_tile_refs

# Ash
ash = load_character('fs_extracted/0003_0000.PAL', 'fs_extracted/0004_0000.UNI', 0x00)
ash_uni = ash.uni_file
ash_s22 = ash_uni.sections[22]

print("=== ASH CRIMSON - Failing TDs ===")
ash_fail = [6, 25, 32, 33, 40, 42, 43, 46, 49]
ash_proj = [308, 310, 315, 361, 379, 380]
for i in ash_fail + ash_proj:
    if i >= len(ash_uni.tile_descriptors):
        print(f"  TD[{i}]: OUT OF RANGE (max={len(ash_uni.tile_descriptors)-1})")
        continue
    td = ash_uni.tile_descriptors[i]
    refs = get_tile_refs(td)
    img = render_sprite(td, ash_s22.data, ash.pal_file.palettes[0])
    status = f"{img.width}x{img.height}" if img else "FAILED"
    hdr = td.header[:8].hex()
    print(f"  TD[{i:3d}] fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} "
          f"wu={td.width_units:2d} hu={td.height_units:2d} flags={td.flags:#010x} "
          f"refs={len(refs):3d} hdr={hdr} -> {status}")

print(f"\nTotal Ash TDs: {len(ash_uni.tile_descriptors)}")

# Athena
ath = load_character('fs_extracted/0009_0003.PAL', 'fs_extracted/0010_0003.UNI', 0x00)
ath_uni = ath.uni_file
ath_s22 = ath_uni.sections[22]

print("\n=== ATHENA ASAMIYA - Failing TDs ===")
ath_fail = [11, 12, 13, 15, 18, 22, 29, 30, 34, 37, 39, 42, 43, 47, 49, 85]
ath_proj = [219, 224]
for i in ath_fail + ath_proj:
    if i >= len(ath_uni.tile_descriptors):
        print(f"  TD[{i}]: OUT OF RANGE (max={len(ath_uni.tile_descriptors)-1})")
        continue
    td = ath_uni.tile_descriptors[i]
    refs = get_tile_refs(td)
    img = render_sprite(td, ath_s22.data, ath.pal_file.palettes[0])
    status = f"{img.width}x{img.height}" if img else "FAILED"
    hdr = td.header[:8].hex()
    print(f"  TD[{i:3d}] fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} "
          f"wu={td.width_units:2d} hu={td.height_units:2d} flags={td.flags:#010x} "
          f"refs={len(refs):3d} hdr={hdr} -> {status}")

print(f"\nTotal Athena TDs: {len(ath_uni.tile_descriptors)}")

# Palette info
print(f"\n=== PALETTE INFO ===")
print(f"Ash PAL: {len(ash.pal_file.palettes)} palettes, {len(ash.pal_file.palettes[0].colors_raw)} colors/palette")
print(f"Athena PAL: {len(ath.pal_file.palettes)} palettes, {len(ath.pal_file.palettes[0].colors_raw)} colors/palette")

# Show all distinct fmt1 values across all TDs
ash_fmts = {}
for td in ash_uni.tile_descriptors:
    f = td.format_byte1
    ash_fmts[f] = ash_fmts.get(f, 0) + 1
print(f"\nAsh fmt1 distribution: {dict(sorted(ash_fmts.items()))}")

ath_fmts = {}
for td in ath_uni.tile_descriptors:
    f = td.format_byte1
    ath_fmts[f] = ath_fmts.get(f, 0) + 1
print(f"Athena fmt1 distribution: {dict(sorted(ath_fmts.items()))}")

# Check fmt0 for failing TDs - it might encode palette info
print("\n=== fmt0 analysis (all TDs) ===")
print("Ash unique fmt0 values:", sorted(set(td.format_byte0 for td in ash_uni.tile_descriptors)))
print("Athena unique fmt0 values:", sorted(set(td.format_byte0 for td in ath_uni.tile_descriptors)))

# Check flags field for failing TDs
print("\n=== Flags analysis ===")
ash_flags = set(td.flags for td in ash_uni.tile_descriptors)
ath_flags = set(td.flags for td in ath_uni.tile_descriptors)
print(f"Ash unique flags: {sorted(f'{v:#x}' for v in ash_flags)}")
print(f"Athena unique flags: {sorted(f'{v:#x}' for v in ath_flags)}")
