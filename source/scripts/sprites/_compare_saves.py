#!/usr/bin/env python3
"""Compare the two Spanish save files to find differences."""
import sys

f1 = 'rom_samples/saves/kofxi.zip.nvmem.default.spanish'
f2 = 'rom_samples/saves/kofxi.zip.nvmem.unlocked.spanish'

with open(f1, 'rb') as f:
    d1 = f.read()
with open(f2, 'rb') as f:
    d2 = f.read()

print(f"File 1 (default):   {len(d1)} bytes")
print(f"File 2 (unlocked):  {len(d2)} bytes")
print()

diffs = []
for i in range(min(len(d1), len(d2))):
    if d1[i] != d2[i]:
        diffs.append(i)

print(f"Total differing bytes: {len(diffs)}")
print()

if not diffs:
    print("Files are identical!")
    sys.exit(0)

# Group consecutive diffs into ranges
ranges = []
start = diffs[0]
end = diffs[0]
for d in diffs[1:]:
    if d == end + 1:
        end = d
    else:
        ranges.append((start, end))
        start = d
        end = d 
ranges.append((start, end))

print(f"Diff ranges: {len(ranges)}")
print()

for rstart, rend in ranges:
    length = rend - rstart + 1
    print(f"--- Offset 0x{rstart:06X}–0x{rend:06X} ({length} bytes) ---")
    # Show context: 16 bytes before and after
    ctx_start = max(0, rstart - 16)
    ctx_end = min(len(d1), rend + 17)
    
    # Show in rows of 16
    row_start = ctx_start & ~0xF
    row_end = (ctx_end + 15) & ~0xF
    
    for row in range(row_start, min(row_end, len(d1)), 16):
        hex1 = []
        hex2 = []
        ascii1 = []
        ascii2 = []
        markers = []
        for col in range(16):
            off = row + col
            if off < len(d1):
                b1 = d1[off]
                b2 = d2[off]
                is_diff = (rstart <= off <= rend) and (b1 != b2)
                if is_diff:
                    hex1.append(f"\033[91m{b1:02X}\033[0m")
                    hex2.append(f"\033[92m{b2:02X}\033[0m")
                else:
                    hex1.append(f"{b1:02X}")
                    hex2.append(f"{b2:02X}")
                ascii1.append(chr(b1) if 32 <= b1 < 127 else '.')
                ascii2.append(chr(b2) if 32 <= b2 < 127 else '.')
            else:
                hex1.append("  ")
                hex2.append("  ")
        
        h1 = ' '.join(hex1)
        h2 = ' '.join(hex2)
        a1 = ''.join(ascii1)
        a2 = ''.join(ascii2)
        
        if any(d1[row+c] != d2[row+c] for c in range(16) if row+c < len(d1)):
            print(f"  0x{row:06X}  default:   {h1}  |{a1}|")
            print(f"  0x{row:06X}  unlocked:  {h2}  |{a2}|")
            print()
        else:
            print(f"  0x{row:06X}  (same)     {h1}  |{a1}|")
    print()
