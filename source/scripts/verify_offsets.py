#!/usr/bin/env python3
"""Verify offset table reading."""
import sys, struct
sys.path.insert(0, 'src')

uni_path = 'fs_extracted/0066_001F.UNI'
with open(uni_path, 'rb') as f:
    uni_data = f.read()

from pal_uni_parser import UNIFile
uni = UNIFile.parse(uni_data)
s10 = uni.sections[10].data

first = struct.unpack_from('<I', s10, 0)[0]
print(f"First u32 (byte 0): 0x{first:X} = {first}")
print(f"Table entries: {first // 4}")

# What the fixed code reads:
print(f"\nFixed code reads from byte 4:")
for i in range(5):
    off = struct.unpack_from('<I', s10, 4 + i*4)[0]
    print(f"  frame[{i}] offset=0x{off:X}")

# How many entries are there really?
table_count = first // 4
print(f"\nTotal table entries: {table_count}")

# Count unique, valid offsets
offsets = set()
for i in range(table_count):
    off = struct.unpack_from('<I', s10, 4 + i*4)[0]
    if off < len(s10) and off >= first:
        offsets.add(off)

print(f"Unique valid offsets: {len(offsets)}")
print(f"Offset range: 0x{min(offsets):X} to 0x{max(offsets):X}")

# But wait - 248 frames parsed, but only 161 unique offsets
# And we have 255 table entries (0x400//4 = 256, minus 1 for byte 0)
# So: 255 entries - some invalid = 248 valid frames, 161 unique

# The real question: why only st={0, 1, 2}?
# Let's look at frames with st > 2
from pal_uni_parser import parse_frame_table
frames = parse_frame_table(s10, len(uni.tile_descriptors))
high_st = [f for f in frames if f.state_type > 2]
print(f"\nFrames with state_type > 2: {len(high_st)}")
for f in high_st[:10]:
    print(f"  Frame {f.index}: dur={f.frame_type} flags=0x{f.flags:02X} st={f.state_type}")
