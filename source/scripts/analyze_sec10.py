#!/usr/bin/env python3
"""Analyze Section 10 raw structure to understand frame boundaries."""
import sys, struct
sys.path.insert(0, 'src')
from pal_uni_parser import UNIFile, parse_frame_table

uni_path = 'fs_extracted/0066_001F.UNI'
with open(uni_path, 'rb') as f:
    uni_data = f.read()

uni = UNIFile.parse(uni_data)
s10 = uni.sections[10]
data = s10.data

print(f"Section 10: total size = {s10.size}")
print(f"First 8 bytes: {data[:8].hex(' ').upper()}")

# First u32 = offset to first frame data (or table_size * 4)
first_val = struct.unpack_from('<I', data, 0)[0]
print(f"First u32: 0x{first_val:X} = {first_val} (table entries = {first_val // 4})")

# Read the offset table
table_entries = first_val // 4
print(f"\nOffset table ({table_entries} entries):")
for i in range(min(table_entries, 30)):
    off = struct.unpack_from('<I', data, i * 4)[0]
    # Read what's at that offset
    if off < len(data):
        hdr = data[off:off+32]
        dur = hdr[0] if len(hdr) > 0 else 0
        flags = hdr[1] if len(hdr) > 1 else 0
        st = hdr[2] if len(hdr) > 2 else 0
        print(f"  [{i:3d}] offset=0x{off:05X} ({off:5d}) dur={dur:3d} flags=0x{flags:02X} st={st:3d}")
    else:
        print(f"  [{i:3d}] offset=0x{off:05X} (OUT OF RANGE)")

# Now parse frames and see their actual offsets
frames = parse_frame_table(data, len(uni.tile_descriptors))
print(f"\nParsed {len(frames)} frames")
print("First 20 frames:")
for f in frames[:20]:
    print(f"  Frame {f.index:3d}: sec_offset=0x{f.offset:05X} size={f.size:3d} dur={f.frame_type:3d} flags=0x{f.flags:02X} st={f.state_type:3d} end={'Y' if f.is_end_frame else 'N'}")
