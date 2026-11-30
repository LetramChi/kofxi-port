#!/usr/bin/env python3
"""Focused save diff analysis: regions only, no exe pattern matching."""
import struct

SAVES_DIR = 'rom_samples/saves'

with open(f'{SAVES_DIR}/save_locked.nvmem', 'rb') as f:
    locked = f.read()
with open(f'{SAVES_DIR}/save_unlocked.nvmem', 'rb') as f:
    unlocked = f.read()

print(f"Save sizes: locked={len(locked)} unlocked={len(unlocked)}")

# Find all differences
diffs = [i for i in range(min(len(locked), len(unlocked)))
         if locked[i] != unlocked[i]]
print(f"Total bytes different: {len(diffs)}")

# Group into regions (gap > 4 bytes = new region)
regions = []
if diffs:
    start = diffs[0]
    prev = diffs[0]
    for d in diffs[1:]:
        if d > prev + 4:
            regions.append((start, prev))
            start = d
        prev = d
    regions.append((start, prev))

print(f"\n{len(regions)} regions of change:\n")

for ri, (rs, re) in enumerate(regions):
    size = re - rs + 1
    # Show wider context
    dump_s = max(0, rs - 16) & ~0xF
    dump_e = min(len(locked), (re + 32) | 0xF) + 1
    
    print(f"--- Region {ri+1}: 0x{rs:04X}-0x{re:04X} ({size} bytes) ---")
    
    for off in range(dump_s, dump_e, 16):
        l_chunk = locked[off:off+16]
        u_chunk = unlocked[off:off+16]
        
        # Build hex with markers for changed bytes
        l_parts = []
        u_parts = []
        any_diff = False
        for j in range(min(16, len(l_chunk))):
            abs_off = off + j
            if abs_off in diffs:
                l_parts.append(f'[{l_chunk[j]:02X}]')
                u_parts.append(f'[{u_chunk[j]:02X}]')
                any_diff = True
            else:
                l_parts.append(f' {l_chunk[j]:02X} ')
                u_parts.append(f' {u_chunk[j]:02X} ')
        
        l_hex = ''.join(l_parts)
        u_hex = ''.join(u_parts)
        l_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in l_chunk)
        
        if any_diff:
            print(f"  LOCK 0x{off:04X}: {l_hex}  {l_asc}")
            u_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in u_chunk)
            print(f"  UNLK 0x{off:04X}: {u_hex}  {u_asc}")
        else:
            print(f"       0x{off:04X}: {l_hex}  {l_asc}")
    print()

# Also summarize the individual byte changes  
print("=== Byte-by-byte changes summary ===\n")
for rs, re in regions:
    for off in range(rs, re + 1):
        if locked[off] != unlocked[off]:
            print(f"  0x{off:04X}: 0x{locked[off]:02X} -> 0x{unlocked[off]:02X}  "
                  f"({locked[off]:3d} -> {unlocked[off]:3d})")

# Analyze the overall structure of the save file
print("\n=== Save file structure analysis ===")
# Check for non-zero regions to understand the layout
for name, data in [("locked", locked), ("unlocked", unlocked)]:
    non_zero_start = None
    non_zero_end = None
    for i in range(len(data)):
        if data[i] != 0:
            if non_zero_start is None:
                non_zero_start = i
            non_zero_end = i
    print(f"  {name}: non-zero data from 0x{non_zero_start:04X} to 0x{non_zero_end:04X}")

# Check for repeating patterns (backup copies)
print("\n=== Check for backup copies in save ===")
half = len(locked) // 2
if locked[:half] == locked[half:]:
    print("  Locked: first half == second half (mirrored)")
else:
    # Check how many bytes differ between halves
    half_diffs = sum(1 for i in range(half) if locked[i] != locked[half + i])
    print(f"  Locked: halves differ by {half_diffs} bytes")
    
if unlocked[:half] == unlocked[half:]:
    print("  Unlocked: first half == second half (mirrored)")
else:
    half_diffs = sum(1 for i in range(half) if unlocked[i] != unlocked[half + i])
    print(f"  Unlocked: halves differ by {half_diffs} bytes")

# Dump the first 512 bytes of save to understand format
print("\n=== First 256 bytes of locked save ===")
for off in range(0, 256, 16):
    chunk = locked[off:off+16]
    if any(b != 0 for b in chunk):
        hex_str = ' '.join(f'{b:02X}' for b in chunk)
        asc_str = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
        print(f"  0x{off:04X}: {hex_str}  {asc_str}")
