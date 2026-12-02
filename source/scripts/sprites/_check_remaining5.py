#!/usr/bin/env python3
"""Check the 5 remaining fmt=0x02 failures."""
import sys, glob
sys.path.insert(0, ".")
from pal_uni_parser import *

pal_files = sorted(glob.glob("fs_extracted/*.PAL"))
for pf in pal_files:
    parts = pf.split("/")[-1].replace(".PAL", "").split("_")
    file_idx = int(parts[0])
    char_idx = parts[1]
    uni_path = f"fs_extracted/{file_idx+1:04d}_{char_idx}.UNI"
    try:
        char = load_character(pf, uni_path)
    except:
        continue
    sec22 = char.uni_file.sections.get(22)
    if not sec22: continue
    pal = char.pal_file.palettes[0]
    for td in char.uni_file.tile_descriptors:
        if td.format_byte1 == 0x02:
            img = render_sprite(td, sec22.data, pal)
            if img is None:
                print(f"Char {char_idx} TD{td.index}: wu={td.width_units} hu={td.height_units} "
                      f"size={len(td.header)+len(td.tile_refs)} header={td.header.hex()}")
