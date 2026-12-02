#!/usr/bin/env python3
"""Analyze remaining unsupported formats: 0x02, 0x05, 0x06."""
import struct, sys, glob
sys.path.insert(0, ".")
from pal_uni_parser import *

pal_files = sorted(glob.glob("fs_extracted/*.PAL"))

samples = {0x02: [], 0x05: [], 0x06: []}

for pf in pal_files:
    parts = pf.split("/")[-1].replace(".PAL", "").split("_")
    file_idx = int(parts[0])
    char_idx = parts[1]
    uni_path = f"fs_extracted/{file_idx+1:04d}_{char_idx}.UNI"
    try:
        char = load_character(pf, uni_path)
    except:
        continue
    for td in char.uni_file.tile_descriptors:
        if td.format_byte1 in samples and len(samples[td.format_byte1]) < 5:
            samples[td.format_byte1].append((char_idx, td))

for fmt, tds in sorted(samples.items()):
    print(f"\n{'='*60}")
    print(f"Format 0x{fmt:02x} samples ({len(tds)}):")
    for char_idx, td in tds:
        print(f"\n  Char {char_idx} TD{td.index}: fmt0={td.format_byte0:#04x} "
              f"wu={td.width_units} hu={td.height_units} flags={td.flags:#x}")
        
        # Determine expected bitmask type
        bitmask_bytes = 4 if td.height_units > 16 else 2
        header_size = 8 + td.width_units * bitmask_bytes
        aligned = (header_size + 3) & ~3
        
        full = td.header + td.tile_refs
        print(f"  Full data: {len(full)} bytes (header={len(td.header)}, refs={len(td.tile_refs)})")
        print(f"  Expected header (u{'32' if bitmask_bytes==4 else '16'} bitmask): {header_size} bytes, aligned={aligned}")
        
        hex_str = ' '.join(f'{b:02x}' for b in full[:64])
        print(f"  Hex: {hex_str}{'...' if len(full)>64 else ''}")
        
        # Try to parse bitmask
        bitmask = []
        for j in range(td.width_units):
            if bitmask_bytes == 4:
                off = 8 + j * 4
                val = struct.unpack_from("<I", full, off)[0] if off + 4 <= len(full) else 0
            else:
                off = 8 + j * 2
                val = struct.unpack_from("<H", full, off)[0] if off + 2 <= len(full) else 0
            bitmask.append(val)
        total_bits = sum(bin(m).count('1') for m in bitmask)
        print(f"  Bitmask bits: {total_bits}")
        
        # Remaining bytes after aligned header
        remaining = len(full) - aligned
        print(f"  Remaining after header: {remaining} bytes")
        if remaining > 0:
            # Try as u16 refs
            n_u16 = remaining // 2
            print(f"  As u16 refs: {n_u16} refs (need {total_bits})")
            if remaining <= 32:
                refs_hex = ' '.join(f'{b:02x}' for b in full[aligned:])
                print(f"  Refs hex: {refs_hex}")
        
        # Show context: neighboring TDs
        # Look at the TD before and after
