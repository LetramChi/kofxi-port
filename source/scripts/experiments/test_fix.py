#!/usr/bin/env python3
"""Quick test of fixed parse_frame_table."""
import sys
sys.path.insert(0, 'src')
from pal_uni_parser import UNIFile, parse_frame_table
from collections import Counter

uni_path = 'fs_extracted/0066_001F.UNI'
with open(uni_path, 'rb') as f:
    uni_data = f.read()

uni = UNIFile.parse(uni_data)
frames = parse_frame_table(uni.sections[10].data, len(uni.tile_descriptors))

print(f"Parsed {len(frames)} frames")
print(f"Frame indices: {frames[0].index} to {frames[-1].index}")
print(f"First 5 frames:")
for f in frames[:5]:
    print(f"  Frame {f.index}: dur={f.frame_type} flags=0x{f.flags:02X} st={f.state_type} size={f.size}")

st_counts = Counter(f.state_type for f in frames)
print(f"\nState type distribution:")
for st, cnt in sorted(st_counts.items()):
    print(f"  st={st}: {cnt} frames")

# Count unique offsets (some frames may alias same data)
unique_off = len(set(f.offset for f in frames))
print(f"\nUnique offsets: {unique_off}")
