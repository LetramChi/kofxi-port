#!/usr/bin/env python3
"""Verify Section 10 offset table layout."""
import sys, struct
sys.path.insert(0, 'src')

uni_path = 'fs_extracted/0066_001F.UNI'
with open(uni_path, 'rb') as f:
    uni_data = f.read()

from pal_uni_parser import UNIFile
uni = UNIFile.parse(uni_data)
s10 = uni.sections[10]
data = s10.data

# Layout hypothesis 1: byte 0 = table_size_indicator, offsets start at byte 4
val0 = struct.unpack_from('<I', data, 0)[0]
print(f"Byte 0: 0x{val0:X} = {val0}")
print(f"  table_entries = {val0 // 4}")

# If val0 = 0x400 = 1024, then table has 256 entries starting at byte 4
# Entry 0 would be at byte 4, entry 1 at byte 8, etc.
print(f"\nHypothesis: offsets start at byte 4")
for i in range(10):
    off = struct.unpack_from('<I', data, 4 + i*4)[0]
    if off < len(data):
        b = data[off]
        print(f"  [{i}] at byte {4+i*4}: offset=0x{off:05X} first_byte=0x{b:02X}")

# But current code reads from byte 0, so:
# [0] reads byte 0 = 0x400 (this is WRONG - it's the size indicator!)
# [1] reads byte 4 = first real offset
print(f"\nCurrent code behavior (reads from byte 0):")
for i in range(5):
    off = struct.unpack_from('<I', data, i*4)[0]
    if off < len(data):
        b = data[off]
        print(f"  frame[{i}] at byte {i*4}: offset=0x{off:05X} first_byte=0x{b:02X}")

# So frame[0] points to 0x400 which is INSIDE the offset table itself!
# The real frames start at frame[1]

print(f"\n\nByte 0x400 content (where frame 0 points):")
chunk = data[0x400:0x400+32]
print(f"  {chunk.hex(' ').upper()}")
# This is 0xB6 0x7D repeated = u16 value 0x7DB6 = 32182
# This looks like a repeated u16 pattern, NOT frame data

# Check: what if byte 0 tells us the offset TO the offset table?
# 0x400 = 1024, and offset table starts at byte 0x400? No, that's the padding.
# Actually: first u32 = offset to first DATA (which includes offset table + frame data)
# The offset table is embedded within that region.

# New hypothesis: Section 10 layout:
#   Bytes 0-3: offset to start of actual data region (0x400)
#   Bytes 4 to 0x400: offset table (u32 entries)
#   Byte 0x400+: frame data

# Let's check: how many u32 values fit between byte 4 and byte 0x400?
table_size = (0x400 - 4) // 4
print(f"\nIf offset table is bytes 4..0x3FF: {table_size} entries")

# Read all those entries
offsets = []
for i in range(table_size):
    off = struct.unpack_from('<I', data, 4 + i*4)[0]
    offsets.append(off)

unique_offsets = sorted(set(offsets))
print(f"Unique offsets: {len(unique_offsets)}")
print(f"First 20: {[f'0x{x:05X}' for x in unique_offsets[:20]]}")

# Check what's at each unique offset
for off in unique_offsets[:10]:
    if off < len(data):
        b = data[off:off+8]
        print(f"  At 0x{off:05X}: {b.hex(' ').upper()}")
