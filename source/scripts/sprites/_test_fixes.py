#!/usr/bin/env python3
"""Test two fixes: (1) 4-byte header alignment, (2) flags as base offset for fmt=0x0A byte refs."""
import struct, sys
sys.path.insert(0, ".")
from pal_uni_parser import *
from PIL import Image

char = load_character("fs_extracted/0003_0000.PAL", "fs_extracted/0004_0000.UNI")
uni = char.uni_file
sec22 = uni.sections[22].data

def render_fixed(td, pixel_data, palette, apply_offset=True, align_header=True):
    """Render with fixes: 4-byte aligned header + flags offset for byte refs."""
    wu = td.width_units
    hu = td.height_units
    fmt = td.format_byte1
    
    use_u32 = (fmt == 0x07)
    bitmask_bytes = 4 if use_u32 else 2
    header_size = 8 + wu * bitmask_bytes
    
    # Fix 1: 4-byte align header
    if align_header:
        aligned_header_size = (header_size + 3) & ~3
    else:
        aligned_header_size = header_size
    
    # Parse bitmask
    bitmask = []
    for j in range(wu):
        if use_u32:
            off = 8 + j * 4
            val = struct.unpack_from("<I", td.header, off)[0] if off + 4 <= len(td.header) else 0
        else:
            off = 8 + j * 2
            val = struct.unpack_from("<H", td.header, off)[0] if off + 2 <= len(td.header) else 0
        bitmask.append(val)
    
    total_bits = sum(bin(m).count('1') for m in bitmask)
    
    # Get the raw data after the fixed header (td.header + td.tile_refs combined)
    # We need to re-parse tile_refs considering alignment
    full_data = td.header + td.tile_refs
    refs_start = aligned_header_size
    refs_data = full_data[refs_start:]
    
    # Parse refs based on format
    refs = []
    offset = td.flags if (apply_offset and fmt in (0x0A, 0x0C)) else 0
    
    if fmt in (0x0A, 0x0C):
        # Byte refs + offset
        for b in refs_data[:total_bits]:
            refs.append(b + offset)
    elif fmt in (0x07, 0x08):
        # u16 refs (absolute)
        for j in range(0, min(len(refs_data) - 1, total_bits * 2), 2):
            refs.append(struct.unpack_from("<H", refs_data, j)[0])
    elif fmt == 0x01:
        base = td.flags
        refs = list(range(base, base + total_bits))
    else:
        return None
    
    if not refs:
        return None
    
    rgba_pal = palette.to_rgba()
    img_w = wu * 8
    img_h = hu * 8
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))
    
    ref_idx = 0
    for col in range(wu):
        mask = bitmask[col]
        for row in range(hu):
            if mask & (1 << row):
                if ref_idx < len(refs):
                    tile_grid = decode_tile_8x8(pixel_data, refs[ref_idx])
                    for py in range(8):
                        for px in range(8):
                            ci = tile_grid[py][px]
                            x = col * 8 + px
                            y = row * 8 + py
                            if x < img_w and y < img_h:
                                img.putpixel((x, y), rgba_pal[ci])
                    ref_idx += 1
    return img

pal = char.pal_file.palettes[0]
import os
os.makedirs("/tmp/kofxi_fixes", exist_ok=True)

# Test TD6 with and without flags offset
td6 = uni.tile_descriptors[6]
print(f"TD6: fmt1={td6.format_byte1:#04x} flags={td6.flags:#010x} wu={td6.width_units} hu={td6.height_units}")

# Original (no fixes)
img_orig = render_fixed(td6, sec22, pal, apply_offset=False, align_header=False)
if img_orig: img_orig.save("/tmp/kofxi_fixes/td6_original.png")

# With flags offset only
img_offset = render_fixed(td6, sec22, pal, apply_offset=True, align_header=False)
if img_offset: img_offset.save("/tmp/kofxi_fixes/td6_with_offset.png")
print(f"  Rendered TD6 with offset={td6.flags}")

# Test TD25 with and without alignment
td25 = uni.tile_descriptors[25]
print(f"\nTD25: fmt1={td25.format_byte1:#04x} flags={td25.flags:#010x} wu={td25.width_units} hu={td25.height_units}")
header_size = 8 + td25.width_units * 2
print(f"  header_size={header_size}, aligned={(header_size+3)&~3}")

img_orig25 = render_fixed(td25, sec22, pal, apply_offset=False, align_header=False)
if img_orig25: img_orig25.save("/tmp/kofxi_fixes/td25_original.png")

img_aligned25 = render_fixed(td25, sec22, pal, apply_offset=False, align_header=True)
if img_aligned25: img_aligned25.save("/tmp/kofxi_fixes/td25_aligned.png")
print(f"  Rendered TD25 both ways")

# Test TD40 with and without alignment
td40 = uni.tile_descriptors[40]
print(f"\nTD40: fmt1={td40.format_byte1:#04x} flags={td40.flags:#010x} wu={td40.width_units} hu={td40.height_units}")
header_size = 8 + td40.width_units * 2
print(f"  header_size={header_size}, aligned={(header_size+3)&~3}")

img_orig40 = render_fixed(td40, sec22, pal, apply_offset=False, align_header=False)
if img_orig40: img_orig40.save("/tmp/kofxi_fixes/td40_original.png")

img_aligned40 = render_fixed(td40, sec22, pal, apply_offset=False, align_header=True)
if img_aligned40: img_aligned40.save("/tmp/kofxi_fixes/td40_aligned.png")
print(f"  Rendered TD40 both ways")

# Test TD33 with both fixes
td33 = uni.tile_descriptors[33]
print(f"\nTD33: fmt1={td33.format_byte1:#04x} flags={td33.flags:#010x} wu={td33.width_units} hu={td33.height_units}")
header_size = 8 + td33.width_units * 2
print(f"  header_size={header_size}, aligned={(header_size+3)&~3}")

img_orig33 = render_fixed(td33, sec22, pal, apply_offset=False, align_header=False)
if img_orig33: img_orig33.save("/tmp/kofxi_fixes/td33_original.png")

img_fixed33 = render_fixed(td33, sec22, pal, apply_offset=True, align_header=True)
if img_fixed33: img_fixed33.save("/tmp/kofxi_fixes/td33_fixed.png")
print(f"  Rendered TD33 both ways")

# Also test all other broken TDs with full fixes
for idx in [42, 43, 46, 49]:
    td = uni.tile_descriptors[idx]
    hs = 8 + td.width_units * 2
    print(f"\nTD{idx}: fmt1={td.format_byte1:#04x} wu={td.width_units} header={hs} aligned={(hs+3)&~3}")
    img = render_fixed(td, sec22, pal, apply_offset=True, align_header=True)
    if img: 
        img.save(f"/tmp/kofxi_fixes/td{idx}_fixed.png")
        print(f"  OK")

print("\nDone! Check /tmp/kofxi_fixes/")
