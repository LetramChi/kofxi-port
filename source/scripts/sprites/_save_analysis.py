#!/usr/bin/env python3
"""Focused save analysis + identify game settings area and character flags."""
import struct

f_def = 'rom_samples/saves/kofxi.zip.nvmem.default.spanish'
f_unl = 'rom_samples/saves/kofxi.zip.nvmem.unlocked.spanish'

with open(f_def, 'rb') as f:
    d_def = f.read()
with open(f_unl, 'rb') as f:
    d_unl = f.read()

# Previous analysis established:
#   SRAM addresses (from descriptor table):
#     0x179229-0x17922F: GS Page 1 (PLAY TIME..BLOOD)
#     0x179230-0x179233: GS Page 2 (FLASH..SE VOLUME)
#     0x179234-0x17923C: Button Settings (A..E buttons)
#     0x179360: TIME RELEASE TYPE
#
# Memory mapping: SH4_addr = file_offset + 0x8C00FF00
#   So SRAM addresses starting at 0x179xxx are WAY above prog_size (0x122820)
#   These are system RAM addresses, not file offsets
#
# NVMEM is the Atomiswave's battery-backed SRAM (128KB)
# The AW maps SRAM to 0x00200000 in the 68K space, but from SH-4 side
# it's accessed via the MAPLE bus at specific DMA addresses.
#
# Let's look at the structure of the save file more carefully.

print("=== NVMEM File Structure ===")
print(f"Size: {len(d_def)} bytes ({len(d_def)//1024} KB)")
print()

# Find all non-zero regions
def find_data_regions(data, label):
    regions = []
    in_data = False
    start = 0
    for i in range(0, len(data), 4):
        word = struct.unpack_from('<I', data, i)[0]
        if word != 0:
            if not in_data:
                start = i
                in_data = True
        else:
            if in_data:
                regions.append((start, i))
                in_data = False
    if in_data:
        regions.append((start, len(data)))
    
    print(f"\n{label}: {len(regions)} data regions")
    for s, e in regions:
        print(f"  0x{s:06X}–0x{e:06X}  ({e-s} bytes)")
    return regions

r_def = find_data_regions(d_def, "default.spanish")
r_unl = find_data_regions(d_unl, "unlocked.spanish")

# Look for known strings in the file
print("\n=== Known Strings ===")
for label, data in [("default", d_def), ("unlocked", d_unl)]:
    strings_found = []
    for s in [b'SXA_TOTAL_TIME', b'SXA_CREDIT', b'SXA_MVSPTIME', b'SXA_MVSPINFO']:
        idx = data.find(s)
        if idx >= 0:
            strings_found.append(f"{s.decode()} @ 0x{idx:06X}")
    print(f"  {label}: {', '.join(strings_found)}")

# Game settings values comparison
# The SRAM structure seems repeated - let's look for patterns
print("\n=== Comparing game settings area ===")
# Based on previous analysis, offsets 0x0064-0x0074 in default have settings-like data
# default: 02 00 00 02 01 02 01 00 01 00 01 00
# Let's check both saves in this area
for off in [0x60, 0x64, 0xC0, 0xC4]:
    chunk_d = d_def[off:off+16]
    chunk_u = d_unl[off:off+16]
    hex_d = ' '.join(f'{b:02X}' for b in chunk_d)
    hex_u = ' '.join(f'{b:02X}' for b in chunk_u)
    if chunk_d != chunk_u:
        print(f"\n  0x{off:04X}:")
        print(f"    default:  {hex_d}")
        print(f"    unlocked: {hex_u}")

# Look for character-related flags in the 0x2C0-0x340 area
print("\n=== Character flag area (0x2C0-0x340) ===")
for off in range(0x2C0, 0x340, 16):
    chunk_d = d_def[off:off+16]
    chunk_u = d_unl[off:off+16]
    hex_d = ' '.join(f'{b:02X}' for b in chunk_d)
    hex_u = ' '.join(f'{b:02X}' for b in chunk_u)
    marker = " *" if chunk_d != chunk_u else ""
    print(f"  0x{off:04X}  def: {hex_d}{marker}")
    if chunk_d != chunk_u:
        print(f"  0x{off:04X}  unl: {hex_u}")

# Count all 0x04 values in unlocked that are 0x00 in default
print("\n=== Bytes that are 0x00 in default but 0x04 in unlocked ===")
count = 0
for i in range(len(d_def)):
    if d_def[i] == 0x00 and d_unl[i] == 0x04:
        count += 1
        if count <= 30:
            print(f"  offset 0x{i:06X}")
print(f"  Total: {count}")

# Count all 0x04 values in default that are 0x00 in unlocked
print("\n=== Bytes that are 0x04 in default but 0x00 in unlocked ===")
count = 0
for i in range(len(d_def)):
    if d_def[i] == 0x04 and d_unl[i] == 0x00:
        count += 1
        if count <= 30:
            print(f"  offset 0x{i:06X}")
print(f"  Total: {count}")

# Compare the older save files too for reference
print("\n=== Comparing with old save files ===")
try:
    with open('rom_samples/saves/save_locked.nvmem', 'rb') as f:
        d_old_locked = f.read()
    with open('rom_samples/saves/save_unlocked.nvmem', 'rb') as f:
        d_old_unlocked = f.read()
    
    print(f"  old locked size:   {len(d_old_locked)}")
    print(f"  old unlocked size: {len(d_old_unlocked)}")
    
    # Check if old locked matches new default
    if d_def == d_old_locked:
        print("  default.spanish == save_locked.nvmem (identical)")
    else:
        diff_count = sum(1 for i in range(min(len(d_def), len(d_old_locked))) if d_def[i] != d_old_locked[i])
        print(f"  default.spanish vs save_locked.nvmem: {diff_count} bytes differ")
    
    # Specifically check game settings area in old saves
    print("\n  Old save game settings (0x60-0x74):")
    for label, data in [("old_locked", d_old_locked), ("old_unlocked", d_old_unlocked)]:
        chunk = data[0x60:0x78]
        print(f"    {label}: {' '.join(f'{b:02X}' for b in chunk)}")
    
    # Old save character area (0x2C0-0x340)
    print("\n  Old save character area changes:")
    for i in range(0x2C0, 0x340):
        if d_old_locked[i] != d_old_unlocked[i]:
            print(f"    0x{i:04X}: locked=0x{d_old_locked[i]:02X} unlocked=0x{d_old_unlocked[i]:02X}")
except FileNotFoundError as e:
    print(f"  Could not load old saves: {e}")
