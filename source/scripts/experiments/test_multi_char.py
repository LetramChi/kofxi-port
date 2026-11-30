#!/usr/bin/env python3
"""Test multiple characters for state_type patterns."""
import sys, glob, os
sys.path.insert(0, 'src')
from pal_uni_parser import UNIFile, parse_frame_table
from collections import Counter

fs_dir = 'fs_extracted'
pals = sorted(glob.glob(os.path.join(fs_dir, '*.PAL')))

for pal_path in pals[:5]:
    basename = os.path.basename(pal_path).replace('.PAL', '')
    parts = basename.split('_')
    if len(parts) != 2:
        continue
    idx = int(parts[0])
    ch = parts[1]
    uni_name = f'{idx+1:04d}_{ch}.UNI'
    uni_path = os.path.join(fs_dir, uni_name)
    if not os.path.exists(uni_path):
        continue
    
    with open(uni_path, 'rb') as f:
        uni = UNIFile.parse(f.read())
    
    frames = parse_frame_table(uni.sections[10].data, len(uni.tile_descriptors))
    st_counts = Counter(f.state_type for f in frames)
    unique_off = len(set(f.offset for f in frames))
    
    print(f'Char 0x{ch}: {len(frames)} frames, {unique_off} unique')
    print(f'  State types: {dict(sorted(st_counts.items()))}')
