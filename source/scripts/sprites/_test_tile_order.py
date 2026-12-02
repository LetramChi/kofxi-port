#!/usr/bin/env python3
"""Diagnose exact pixel ordering in 8x8 tiles."""
import struct, os
from pal_uni_parser import load_character, get_tile_refs, decode_tile_8x8, render_sprite
from PIL import Image
import numpy as np

os.makedirs('/tmp/kofxi_test', exist_ok=True)

ash = load_character('fs_extracted/0003_0000.PAL', 'fs_extracted/0004_0000.UNI', 0x00)
uni = ash.uni_file
s22 = uni.sections[22]
pal0 = ash.pal_file.palettes[0]

ref = Image.open('sprites ejemplos/Ash Crimson/Ash Crimson_0.png').convert('RGBA')
ref_arr = np.array(ref)
print(f"Ref: {ref.width}x{ref.height}")

td0 = uni.tile_descriptors[0]

# 1. Determine color conversion
convs = {
    '*255//31': lambda v5: v5 * 255 // 31,
    '<<3':     lambda v5: v5 << 3,
    'replicate': lambda v5: (v5 << 3) | (v5 >> 2),
}

ref_colors = set()
for y in range(ref_arr.shape[0]):
    for x in range(ref_arr.shape[1]):
        if ref_arr[y, x, 3] > 0:
            ref_colors.add(tuple(ref_arr[y, x, :3]))
print(f"Unique ref colors: {len(ref_colors)}")

best_conv_name = None
best_conv_pal = None
best_overlap = 0

for conv_name, conv_f in convs.items():
    pal_colors = []
    for i, val in enumerate(pal0.colors_raw):
        if i == 0:
            pal_colors.append((0,0,0,0))
            continue
        r = conv_f((val >> 10) & 0x1F)
        g = conv_f((val >> 5) & 0x1F)
        b = conv_f(val & 0x1F)
        pal_colors.append((r, g, b, 255))
    pal_set = set(c[:3] for c in pal_colors if c[3] > 0)
    overlap = len(pal_set & ref_colors)
    print(f"  {conv_name}: {overlap}/{len(pal_set)} match ref")
    if overlap > best_overlap:
        best_overlap = overlap
        best_conv_name = conv_name
        best_conv_pal = pal_colors

print(f"Best: {best_conv_name}")

color_to_idx = {}
for pi in range(16):
    c = best_conv_pal[pi]
    if c[3] == 0: continue
    color_to_idx[c[:3]] = pi

ref_pix = np.full((ref_arr.shape[0], ref_arr.shape[1]), -1, dtype=int)
unmapped = 0
for y in range(ref_arr.shape[0]):
    for x in range(ref_arr.shape[1]):
        if ref_arr[y, x, 3] > 0:
            c = tuple(ref_arr[y, x, :3])
            if c in color_to_idx:
                ref_pix[y, x] = color_to_idx[c]
            else:
                ref_pix[y, x] = -2
                unmapped += 1

mapped = (ref_pix >= 0).sum()
print(f"Mapped: {mapped}, unmapped: {unmapped}, transparent: {(ref_pix == -1).sum()}")

# 2. Compare decode variants
td = td0
wu = td.width_units
hu = td.height_units
refs_list = get_tile_refs(td)

bitmask = []
for j in range(wu):
    off = 8 + j * 2
    if off + 2 <= len(td.header):
        bitmask.append(struct.unpack_from("<H", td.header, off)[0])
    else:
        bitmask.append(0)

def decode_v(pd, ti, v):
    off = ti * 32
    g = [[0]*8 for _ in range(8)]
    if off+32 > len(pd): return g
    if v == 'col_hi':
        for c in range(8):
            for rb in range(4):
                b = pd[off+c*4+rb]; g[rb*2][c]=(b>>4)&0xF; g[rb*2+1][c]=b&0xF
    elif v == 'col_lo':
        for c in range(8):
            for rb in range(4):
                b = pd[off+c*4+rb]; g[rb*2][c]=b&0xF; g[rb*2+1][c]=(b>>4)&0xF
    elif v == 'row_hi':
        for r in range(8):
            for cb in range(4):
                b = pd[off+r*4+cb]; g[r][cb*2]=(b>>4)&0xF; g[r][cb*2+1]=b&0xF
    elif v == 'row_lo':
        for r in range(8):
            for cb in range(4):
                b = pd[off+r*4+cb]; g[r][cb*2]=b&0xF; g[r][cb*2+1]=(b>>4)&0xF
    elif v == 'twiddle_hi':
        # Morton/Z-curve for 8x8, hi-nibble first
        for ni in range(64):
            byte_i = ni // 2
            b = pd[off + byte_i]
            pv = (b >> 4) & 0xF if ni % 2 == 0 else b & 0xF
            x = ((ni >> 0) & 1) | (((ni >> 2) & 1) << 1) | (((ni >> 4) & 1) << 2)
            y = ((ni >> 1) & 1) | (((ni >> 3) & 1) << 1) | (((ni >> 5) & 1) << 2)
            g[y][x] = pv
    elif v == 'twiddle_lo':
        for ni in range(64):
            byte_i = ni // 2
            b = pd[off + byte_i]
            pv = b & 0xF if ni % 2 == 0 else (b >> 4) & 0xF
            x = ((ni >> 0) & 1) | (((ni >> 2) & 1) << 1) | (((ni >> 4) & 1) << 2)
            y = ((ni >> 1) & 1) | (((ni >> 3) & 1) << 1) | (((ni >> 5) & 1) << 2)
            g[y][x] = pv
    elif v == 'twiddle_yx_hi':
        # Y in even bits, X in odd bits
        for ni in range(64):
            byte_i = ni // 2
            b = pd[off + byte_i]
            pv = (b >> 4) & 0xF if ni % 2 == 0 else b & 0xF
            y = ((ni >> 0) & 1) | (((ni >> 2) & 1) << 1) | (((ni >> 4) & 1) << 2)
            x = ((ni >> 1) & 1) | (((ni >> 3) & 1) << 1) | (((ni >> 5) & 1) << 2)
            g[y][x] = pv
    elif v == 'twiddle_yx_lo':
        for ni in range(64):
            byte_i = ni // 2
            b = pd[off + byte_i]
            pv = b & 0xF if ni % 2 == 0 else (b >> 4) & 0xF
            y = ((ni >> 0) & 1) | (((ni >> 2) & 1) << 1) | (((ni >> 4) & 1) << 2)
            x = ((ni >> 1) & 1) | (((ni >> 3) & 1) << 1) | (((ni >> 5) & 1) << 2)
            g[y][x] = pv
    return g

ALL_VARIANTS = ['col_hi', 'col_lo', 'row_hi', 'row_lo',
                'twiddle_hi', 'twiddle_lo', 'twiddle_yx_hi', 'twiddle_yx_lo']

print(f"\n=== Ordering comparison (Ash TD[0], {wu}x{hu}, {len(refs_list)} tiles) ===")
print(f"TD[0] flags = {td.flags} => base tile index")

# Corrected refs: start from td.flags instead of 0
corrected_refs = [td.flags + i for i in range(len(refs_list))]

# Test col-major + twiddle_yx_lo with corrected base
total_match = 0
total_compare = 0
ri = 0
for col in range(wu):
    mask = bitmask[col] if col < len(bitmask) else 0
    for row in range(hu):
        if mask & (1 << row):
            if ri < len(corrected_refs):
                tg = decode_v(s22.data, corrected_refs[ri], 'twiddle_yx_lo')
                x0, y0 = col*8, row*8
                for py in range(8):
                    for px in range(8):
                        x, y = x0+px, y0+py
                        if x < ref_pix.shape[1] and y < ref_pix.shape[0]:
                            rp = ref_pix[y, x]
                            if rp >= 0:
                                if tg[py][px] == rp: total_match += 1
                                total_compare += 1
            ri += 1
pct = total_match*100/total_compare if total_compare > 0 else 0
print(f"  col-major + twiddle_yx_lo + base={td.flags}: {total_match}/{total_compare} ({pct:.1f}%)")

# Also check without offset for comparison
total_match2 = 0
ri = 0
for col in range(wu):
    mask = bitmask[col] if col < len(bitmask) else 0
    for row in range(hu):
        if mask & (1 << row):
            if ri < len(refs_list):
                tg = decode_v(s22.data, refs_list[ri], 'twiddle_yx_lo')
                x0, y0 = col*8, row*8
                for py in range(8):
                    for px in range(8):
                        x, y = x0+px, y0+py
                        if x < ref_pix.shape[1] and y < ref_pix.shape[0]:
                            rp = ref_pix[y, x]
                            if rp >= 0:
                                if tg[py][px] == rp: total_match2 += 1
            ri += 1
print(f"  col-major + twiddle_yx_lo + base=0: {total_match2}/{total_compare} ({total_match2*100/total_compare:.1f}%)")

# 3. Search: which tile_id actually matches each grid position?
# For a few ref positions with good coverage, brute-force search all tiles
print("\n=== Searching for correct tile IDs ===")
total_tiles = len(s22.data) // 32
print(f"Total tiles in S22: {total_tiles}")
print(f"TD[0] says {len(refs_list)} tiles, wu={wu}, hu={hu}")
print(f"TD[0] flags (bytes 4-7): 0x{td.flags:08X}")
print(f"TD[0] header bytes 0-7: {td.header[:8].hex()}")

# Build grid positions with good reference coverage
good_positions = []
ri = 0
for col in range(wu):
    mask = bitmask[col] if col < len(bitmask) else 0
    for row in range(hu):
        if mask & (1 << row):
            if ri < len(refs_list):
                x0, y0 = col*8, row*8
                if x0+8 <= ref_pix.shape[1] and y0+8 <= ref_pix.shape[0]:
                    tr = ref_pix[y0:y0+8, x0:x0+8]
                    valid = (tr >= 0).sum()
                    if valid >= 48:
                        good_positions.append((col, row, ri, refs_list[ri], tr, valid))
            ri += 1

print(f"Grid positions with >=48 valid ref pixels: {len(good_positions)}")

# For first 5 good positions, search ALL tiles for best match with each variant
for gp in good_positions[:5]:
    col, row, order_idx, assigned_tid, tr, valid = gp
    print(f"\nGrid({col},{row}), order_idx={order_idx}, assigned_tid={assigned_tid}, valid={valid}")
    print(f"  Ref row 0: {'  '.join(f'{tr[0,pc]:2d}' for pc in range(8))}")
    
    for v in ALL_VARIANTS:
        best_tid = -1
        best_match = 0
        for tid in range(min(total_tiles, 500)):  # search first 500 tiles
            tg = decode_v(s22.data, tid, v)
            m = sum(1 for pr in range(8) for pc in range(8) if tr[pr,pc]>=0 and tg[pr][pc]==tr[pr,pc])
            if m > best_match:
                best_match = m
                best_tid = tid
        if best_match > valid * 0.5:
            print(f"  {v}: best_tid={best_tid}, match={best_match}/{valid} ({best_match*100/valid:.1f}%)")

# Also check: does row-major iteration (row,col) instead of (col,row) change assignment?
print("\n=== Tile placement order: col-major vs row-major ===")
colmaj_map = {}  # (col,row) -> ref_idx
ri = 0
for col in range(wu):
    mask = bitmask[col] if col < len(bitmask) else 0
    for row in range(hu):
        if mask & (1 << row):
            colmaj_map[(col,row)] = ri
            ri += 1

rowmaj_map = {}  # (col,row) -> ref_idx
ri = 0
for row in range(hu):
    for col in range(wu):
        mask = bitmask[col] if col < len(bitmask) else 0
        if mask & (1 << row):
            rowmaj_map[(col,row)] = ri
            ri += 1

print("  Grid position -> tile index mapping:")
print(f"  {'Pos':>8s} {'col-major':>10s} {'row-major':>10s}")
for pos in sorted(colmaj_map.keys()):
    cm = colmaj_map.get(pos, '-')
    rm = rowmaj_map.get(pos, '-')
    if cm != rm:
        print(f"  ({pos[0]:2d},{pos[1]:2d}) {cm:>10} {rm:>10} {'<-- DIFF' if cm != rm else ''}")

