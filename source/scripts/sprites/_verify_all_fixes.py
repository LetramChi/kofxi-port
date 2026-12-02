#!/usr/bin/env python3
"""Verify all user-reported broken TDs render correctly with the fixes applied."""
import sys, os
sys.path.insert(0, ".")
from pal_uni_parser import *
from PIL import Image

os.makedirs("/tmp/kofxi_verify", exist_ok=True)

# Ash Crimson
ash = load_character("fs_extracted/0003_0000.PAL", "fs_extracted/0004_0000.UNI")
ash_sec22 = ash.uni_file.sections[22].data
ash_pal0 = ash.pal_file.palettes[0]

ash_broken_tds = [6, 25, 32, 33, 40, 42, 43, 46, 49]
ash_projectile_tds = [(308, 8), (310, 8), (315, 8), (361, 8), (379, 8), (380, 8)]

print("=== Ash Crimson character TDs ===")
for idx in ash_broken_tds:
    td = ash.uni_file.tile_descriptors[idx]
    img = render_sprite(td, ash_sec22, ash_pal0)
    status = "OK" if img else "FAILED"
    info = f"fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} flags={td.flags:#x}"
    if img:
        img.save(f"/tmp/kofxi_verify/ash_td{idx}.png")
    print(f"  TD{idx}: {status} ({info})")

print("\n=== Ash Crimson projectile TDs (with palette) ===")
for idx, pal_idx in ash_projectile_tds:
    td = ash.uni_file.tile_descriptors[idx]
    pal = ash.pal_file.palettes[td.format_byte0] if td.format_byte0 < len(ash.pal_file.palettes) else ash_pal0
    img = render_sprite(td, ash_sec22, pal)
    status = "OK" if img else "FAILED"
    print(f"  TD{idx}: {status} (fmt0={td.format_byte0:#04x}→pal {td.format_byte0}, fmt1={td.format_byte1:#04x})")
    if img:
        img.save(f"/tmp/kofxi_verify/ash_td{idx}_pal{td.format_byte0}.png")

# Athena Asamiya
athena = load_character("fs_extracted/0013_0005.PAL", "fs_extracted/0014_0005.UNI")
athena_sec22 = athena.uni_file.sections[22].data
athena_pal0 = athena.pal_file.palettes[0]

athena_broken_tds = [11, 12, 13, 15, 18, 22, 29, 30, 34, 37, 39, 42, 43, 47, 49, 85]
athena_projectile_tds = [(219, 14), (224, 14)]

print("\n=== Athena Asamiya character TDs ===")
for idx in athena_broken_tds:
    if idx >= len(athena.uni_file.tile_descriptors):
        print(f"  TD{idx}: SKIPPED (out of range)")
        continue
    td = athena.uni_file.tile_descriptors[idx]
    img = render_sprite(td, athena_sec22, athena_pal0)
    status = "OK" if img else "FAILED"
    info = f"fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} flags={td.flags:#x}"
    if img:
        img.save(f"/tmp/kofxi_verify/athena_td{idx}.png")
    print(f"  TD{idx}: {status} ({info})")

print("\n=== Athena Asamiya projectile TDs (with palette) ===")
for idx, pal_idx in athena_projectile_tds:
    if idx >= len(athena.uni_file.tile_descriptors):
        print(f"  TD{idx}: SKIPPED (out of range)")
        continue
    td = athena.uni_file.tile_descriptors[idx]
    pal = athena.pal_file.palettes[td.format_byte0] if td.format_byte0 < len(athena.pal_file.palettes) else athena_pal0
    img = render_sprite(td, athena_sec22, pal)
    status = "OK" if img else "FAILED"
    print(f"  TD{idx}: {status} (fmt0={td.format_byte0:#04x}→pal {td.format_byte0}, fmt1={td.format_byte1:#04x})")
    if img:
        img.save(f"/tmp/kofxi_verify/athena_td{idx}_pal{td.format_byte0}.png")

# Overall render rate test
print("\n=== Overall render rate ===")
for name, char_data in [("Ash", ash), ("Athena", athena)]:
    uni = char_data.uni_file
    sec22 = uni.sections[22].data
    pal = char_data.pal_file.palettes[0]
    total = len(uni.tile_descriptors)
    ok = 0
    fail = 0
    for td in uni.tile_descriptors:
        try:
            img = render_sprite(td, sec22, pal)
            if img:
                ok += 1
            else:
                fail += 1
        except Exception as e:
            fail += 1
    print(f"  {name}: {ok}/{total} rendered ({ok*100/total:.1f}%), {fail} failed")

print("\nDone!")
