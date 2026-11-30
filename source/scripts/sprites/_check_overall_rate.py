#!/usr/bin/env python3
"""Check remaining failures across ALL characters."""
import sys, glob
sys.path.insert(0, ".")
from pal_uni_parser import *
from collections import Counter

pal_files = sorted(glob.glob("fs_extracted/*.PAL"))
total_all = 0
ok_all = 0
fail_by_fmt = Counter()

for pf in pal_files:
    parts = pf.split("/")[-1].replace(".PAL", "").split("_")
    file_idx = int(parts[0])
    char_idx = parts[1]
    uni_path = f"fs_extracted/{file_idx+1:04d}_{char_idx}.UNI"
    
    try:
        char = load_character(pf, uni_path)
    except:
        continue
    
    uni = char.uni_file
    sec22 = uni.sections.get(22)
    if not sec22:
        continue
    pal = char.pal_file.palettes[0]
    
    for td in uni.tile_descriptors:
        total_all += 1
        try:
            img = render_sprite(td, sec22.data, pal)
            if img:
                ok_all += 1
            else:
                fail_by_fmt[td.format_byte1] += 1
        except Exception as e:
            fail_by_fmt[f"{td.format_byte1:#04x}_err"] += 1

print(f"Overall: {ok_all}/{total_all} rendered ({ok_all*100/total_all:.1f}%)")
print(f"Failed: {total_all - ok_all}")
print(f"\nFailures by format:")
for fmt, count in sorted(fail_by_fmt.items()):
    print(f"  fmt1={fmt:#04x}: {count} failures" if isinstance(fmt, int) else f"  {fmt}: {count}")
