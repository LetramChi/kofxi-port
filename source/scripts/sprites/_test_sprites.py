#!/usr/bin/env python3
"""Test fixed sprite rendering across all characters."""
import struct, os, glob
from pal_uni_parser import load_character, render_sprite
from PIL import Image

# Find all PAL/UNI pairs
pal_files = sorted(glob.glob('fs_extracted/*.PAL'))

print("=== Render results across all characters ===")
total_ok = 0
total_fail = 0
total_tds = 0

for pf in pal_files:
    # PAL file: NNNN_CCCC.PAL, UNI file: (NNNN+1)_CCCC.UNI
    base = os.path.basename(pf)
    idx = int(base.split('_')[0])
    char_hex = base.split('_')[1].split('.')[0]
    try:
        char_idx = int(char_hex, 16)
    except ValueError:
        continue
    
    uf = pf.replace('.PAL', '.UNI').replace(f'{idx:04d}', f'{idx+1:04d}')
    if not os.path.exists(uf):
        continue
    
    try:
        char = load_character(pf, uf, char_idx)
    except Exception as e:
        print(f"  LOAD FAIL: {base} - {e}")
        continue
    
    uni = char.uni_file
    s22 = uni.sections.get(22)
    if not s22:
        continue
    pal0 = char.pal_file.palettes[0]
    tds = uni.tile_descriptors
    
    ok = 0
    fail_by_fmt = {}
    for td in tds:
        img = render_sprite(td, s22.data, pal0)
        if img:
            ok += 1
        else:
            fmt = td.format_byte1
            fail_by_fmt[fmt] = fail_by_fmt.get(fmt, 0) + 1
    
    total_fail_count = sum(fail_by_fmt.values())
    total_ok += ok
    total_fail += total_fail_count
    total_tds += len(tds)
    
    pct = ok * 100 / len(tds) if tds else 0
    fail_str = ', '.join(f'0x{k:02x}:{v}' for k,v in sorted(fail_by_fmt.items())) if fail_by_fmt else ''
    print(f"  Char 0x{char_idx:02x}: {ok}/{len(tds)} ({pct:.0f}%) {fail_str}")

pct_total = total_ok * 100 / total_tds if total_tds else 0
print(f"\nTOTAL: {total_ok}/{total_tds} ({pct_total:.1f}%) OK, {total_fail} failed")



