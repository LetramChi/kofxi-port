#!/usr/bin/env python3
"""Deep analysis of Section 4 (Move Definitions) and correlation with Section 10."""
import sys, struct
sys.path.insert(0, 'src')
from pal_uni_parser import UNIFile, parse_section_records, parse_frame_table

uni_path = 'fs_extracted/0066_001F.UNI'
with open(uni_path, 'rb') as f:
    uni_data = f.read()

uni = UNIFile.parse(uni_data)
s10 = uni.sections[10]
frames = parse_frame_table(s10.data, len(uni.tile_descriptors))
frame_map = {f.index: f for f in frames}

print("=== Section 4 Deep Analysis ===")
s4 = uni.sections[4]
recs = parse_section_records(s4.data)
print(f"Total move definitions: {len(recs)}")

# Look at structure of first few records
for r in recs[:5]:
    print(f"\nMove {r.index}: size={r.size}")
    data = r.data
    # First 2 bytes might be count?
    if len(data) >= 2:
        count = struct.unpack_from('<H', data, 0)[0]
        print(f"  First u16 (count?): {count}")
    # Rest seems to be offsets
    offsets = []
    for i in range(0, len(data), 2):
        val = struct.unpack_from('<H', data, i)[0]
        offsets.append(val)
    print(f"  All u16 values: {[f'{x:04X}' for x in offsets[:15]]}")

# Key insight: Section 4 records contain u16 offsets INTO Section 10
# These likely define START of each animation within the frame table
# Let's see what those offsets point to in Sec 10

print("\n\n=== Correlating Section 4 offsets with Section 10 frames ===")
# Sec 10 has a u32 offset table at start
s10_first_val = struct.unpack_from('<I', s10.data, 0)[0]
table_count = s10_first_val // 4 if s10_first_val > 0 and s10_first_val % 4 == 0 else 0
print(f"Section 10: first value = 0x{s10_first_val:X}, table_count = {table_count}")

# Each frame in Sec 10 has an offset within the section data
# Section 4 offsets might be absolute within Sec 10 data
for mi, rec in enumerate(recs[:20]):
    if rec.size < 4:
        continue
    # Skip first u16 (count?), read rest as offsets
    offsets = []
    for i in range(2, min(rec.size, 20), 2):
        val = struct.unpack_from('<H', rec.data, i)[0]
        offsets.append(val)
    
    # Check if these offsets match frame offsets in Sec 10
    frame_offs = [f.offset for f in frames]
    matching = sum(1 for o in offsets if o in frame_offs)
    print(f"Move {mi:3d}: {len(offsets)} offsets, {matching} match frame table")

# Let's also examine Section 19 (Anim Config)
print("\n\n=== Section 19 (Anim Config) ===")
s19 = uni.sections[19]
data = s19.data
print(f"Size: {s19.size}")
print(f"First 32 bytes: {data[:32].hex(' ').upper()}")
off_base = struct.unpack_from('<H', data, 0)[0]
data_size = struct.unpack_from('<H', data, 2)[0]
print(f"offset_base: 0x{off_base:X}, data_size: {data_size}")
print(f"Bytes 4-16 (padding?): {data[4:16].hex(' ').upper()}")
