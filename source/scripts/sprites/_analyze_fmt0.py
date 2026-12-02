#!/usr/bin/env python3
"""Analyze fmt=0x00 tile descriptors to understand the format."""
import struct, sys
sys.path.insert(0, ".")
from pal_uni_parser import *

# Load all character files
import glob
pal_files = sorted(glob.glob("fs_extracted/*.PAL"))

print("=== Scanning ALL characters for fmt=0x00 TDs ===")
all_fmt0_tds = []

for pf in pal_files:
    idx_str = pf.split("/")[-1].split("_")[1]  # Get char index hex
    char_hex = idx_str.split(".")[0]
    
    # Find matching UNI file
    uf = pf.replace(".PAL", ".UNI").replace("_" + idx_str.split(".")[0], "_" + idx_str.split(".")[0], 1)
    # Better: construct from PAL path
    parts = pf.split("/")[-1].replace(".PAL", "").split("_")
    file_idx = int(parts[0])
    char_idx = parts[1]
    uni_path = f"fs_extracted/{file_idx+1:04d}_{char_idx}.UNI"
    
    try:
        char = load_character(pf, uni_path)
    except:
        continue
    
    for td in char.uni_file.tile_descriptors:
        if td.format_byte1 == 0x00:
            all_fmt0_tds.append((char_idx, td))

print(f"Found {len(all_fmt0_tds)} fmt=0x00 TDs across all characters\n")

# Analyze structure
for char_idx, td in all_fmt0_tds[:20]:
    print(f"Char {char_idx} TD{td.index}: fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} "
          f"wu={td.width_units} hu={td.height_units} flags={td.flags:#x}")
    header_hex = ' '.join(f'{b:02x}' for b in td.header)
    refs_hex = ' '.join(f'{b:02x}' for b in td.tile_refs[:64])
    print(f"  Header: {header_hex}")
    print(f"  TileRefs ({len(td.tile_refs)} bytes): {refs_hex}{'...' if len(td.tile_refs)>64 else ''}")
    
    # Try to interpret: maybe fmt=0x00 is like fmt=0x01 but with flags as base offset?
    # Parse bitmask
    bitmask = []
    for j in range(td.width_units):
        off = 8 + j * 2
        val = struct.unpack_from("<H", td.header, off)[0] if off + 2 <= len(td.header) else 0
        bitmask.append(val)
    total_bits = sum(bin(m).count('1') for m in bitmask)
    print(f"  Bitmask bits: {total_bits}")
    print(f"  If sequential from flags={td.flags}: tiles [{td.flags}..{td.flags+total_bits-1}]")
    
    # Check if tile_refs might contain anything useful
    if td.tile_refs:
        # Try as u16 refs
        u16_refs = []
        for j in range(0, min(len(td.tile_refs)-1, 20), 2):
            u16_refs.append(struct.unpack_from("<H", td.tile_refs, j)[0])
        print(f"  As u16: {u16_refs}")
    print()

# Focus on Ash TD32
print("="*60)
print("Detailed analysis of Ash TD32:")
ash = load_character("fs_extracted/0003_0000.PAL", "fs_extracted/0004_0000.UNI")
td32 = ash.uni_file.tile_descriptors[32]
print(f"fmt0={td32.format_byte0:#04x} fmt1={td32.format_byte1:#04x} "
      f"wu={td32.width_units} hu={td32.height_units} flags={td32.flags:#x}")
full = td32.header + td32.tile_refs
print(f"Full data ({len(full)} bytes):")
for i in range(0, len(full), 16):
    chunk = full[i:i+16]
    hex_str = ' '.join(f'{b:02x}' for b in chunk)
    print(f"  +{i:3d}: {hex_str}")

# What's the context? What TDs are around it?
for i in range(30, 35):
    td = ash.uni_file.tile_descriptors[i]
    print(f"\nTD{i}: fmt0={td.format_byte0:#04x} fmt1={td.format_byte1:#04x} "
          f"wu={td.width_units} hu={td.height_units} flags={td.flags:#x}")
    refs = get_tile_refs(td)
    if refs:
        print(f"  refs count={len(refs)}, range=[{min(refs)},{max(refs)}]")
