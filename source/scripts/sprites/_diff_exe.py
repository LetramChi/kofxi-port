#!/usr/bin/env python3
"""Compare current .dec with .bak to list ALL modifications."""
import struct

with open('decrypted/ax3201p01.fmem1.dec', 'rb') as f:
    cur = f.read()
with open('decrypted/ax3201p01.fmem1.dec.bak', 'rb') as f:
    bak = f.read()

print(f"Current .dec: {len(cur)} bytes")
print(f"Backup .bak:  {len(bak)} bytes")

diffs = []
for i in range(min(len(cur), len(bak))):
    if cur[i] != bak[i]:
        diffs.append(i)

print(f"Total differing bytes: {len(diffs)}")
print()

# Group consecutive diffs
ranges = []
if diffs:
    start = diffs[0]
    end = diffs[0]
    for d in diffs[1:]:
        if d <= end + 4:  # allow small gaps
            end = d
        else:
            ranges.append((start, end))
            start = d
            end = d
    ranges.append((start, end))

print(f"Diff ranges: {len(ranges)}")
print()

# Known patch identifiers
known = {
    (0x10, 0x1F): "Header: publisher",
    (0x20, 0x3F): "Header: game_title",
    (0x40, 0x47): "Header: build_date",
}

for rstart, rend in ranges:
    length = rend - rstart + 1
    
    # Try to identify what this patch is
    desc = ""
    for (ks, ke), label in known.items():
        if rstart >= ks and rend <= ke:
            desc = f" [{label}]"
            break
    
    # Check if this is in the unlock-chars patch area
    if 0x06B0B0 <= rstart <= 0x06B130:
        desc = " [unlock-chars cluster 1]"
    elif 0x06C780 <= rstart <= 0x06C800:
        desc = " [unlock-chars cluster 2]"
    elif 0x100024 <= rstart <= 0x100030:
        desc = " [ADELHIDE→ADELHEID string]"
    elif 0x0FF000 <= rstart <= 0x100100:
        desc = " [menu data area]"
    elif 0x04B000 <= rstart <= 0x04D000:
        desc = " [descriptor/config area]"
    elif 0x110000 <= rstart <= 0x120000:
        desc = " [debug/PS flags area]"
    
    print(f"  0x{rstart:06X}–0x{rend:06X}  ({length} bytes){desc}")
    
    # Show the bytes
    for off in range(rstart, rend + 1, 16):
        chunk_end = min(off + 16, rend + 1)
        bak_hex = ' '.join(f'{bak[i]:02X}' for i in range(off, chunk_end))
        cur_hex = ' '.join(f'{cur[i]:02X}' for i in range(off, chunk_end))
        
        # Try ASCII for string areas
        bak_asc = ''.join(chr(bak[i]) if 32 <= bak[i] < 127 else '.' for i in range(off, chunk_end))
        cur_asc = ''.join(chr(cur[i]) if 32 <= cur[i] < 127 else '.' for i in range(off, chunk_end))
        
        if bak_hex != cur_hex:
            print(f"    0x{off:06X}  bak: {bak_hex}  |{bak_asc}|")
            print(f"    0x{off:06X}  cur: {cur_hex}  |{cur_asc}|")
    print()
