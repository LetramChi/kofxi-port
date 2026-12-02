#!/usr/bin/env python3
import sys, struct
sys.path.insert(0, 'src')
from pal_uni_parser import UNIFile, parse_section_records, parse_animation_sequences, parse_frame_table
from collections import Counter

uni_path = 'fs_extracted/0066_001F.UNI'
with open(uni_path, 'rb') as f:
    uni_data = f.read()

print(f'UNI size: {len(uni_data)}')
uni = UNIFile.parse(uni_data)
print(f'Sections: {sorted(uni.sections.keys())}')
print(f'Tile descriptors: {len(uni.tile_descriptors)}')
print(f'Frame offsets: {len(uni.frame_offsets)}')

print(f'\n=== Key Sections ===')
for sid in [3, 4, 10, 17, 18, 19]:
    if sid in uni.sections:
        sec = uni.sections[sid]
        names = {3:'Anim Seq', 4:'Move Def', 10:'Frames', 17:'Timing', 18:'Ext Frame', 19:'Anim Config'}
        print(f'Sec {sid:2d}: {names.get(sid,""):12s} size={sec.size:6d}')

if 3 in uni.sections:
    seqs = parse_animation_sequences(uni.sections[3].data)
    print(f'\nSection 3: {len(seqs)} sequences')
    for s in seqs[:20]:
        unique = len(set(s.frame_indices))
        print(f'  Seq {s.index:2d}: off=0x{s.offset:04x} sz={s.size:4d} refs={len(s.frame_indices):4d} uniq={unique:3d}')

if 4 in uni.sections:
    recs = parse_section_records(uni.sections[4].data)
    print(f'\nSection 4: {len(recs)} move definitions')
    for r in recs[:30]:
        print(f'  Move {r.index:3d}: off=0x{r.offset:04x} sz={r.size:4d} {r.data[:12].hex(" ").upper()}')

if 10 in uni.sections:
    frames = parse_frame_table(uni.sections[10].data, len(uni.tile_descriptors))
    print(f'\nSection 10: {len(frames)} frames')
    end_frames = sum(1 for f in frames if f.is_end_frame)
    print(f'  End frames (0x80): {end_frames}')
    
    st_counts = Counter(f.state_type for f in frames)
    print(f'  State types: {len(st_counts)} unique')
    for st, cnt in sorted(st_counts.items()):
        print(f'    st={st:3d}: {cnt:4d}')
    
    groups = []
    current = []
    for fr in frames:
        current.append(fr)
        if fr.is_end_frame:
            groups.append(current)
            current = []
    if current:
        groups.append(current)
    print(f'\n  Heuristic groups: {len(groups)}')
    for i, g in enumerate(groups[:20]):
        sts = sorted(set(f.state_type for f in g))
        print(f'    A{i:2d}: f{g[0].index}-{g[-1].index} ({len(g)}f) st={sts}')
