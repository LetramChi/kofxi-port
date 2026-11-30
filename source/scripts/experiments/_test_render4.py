#!/usr/bin/env python3
"""
Bitmask-based sprite rendering from UNI tile descriptors.

Key discovery: bytes 8-27 of each tile descriptor are 10 u16 bitmask values.
Each bit indicates whether an 8x8 tile is present at that grid position.
The tile_refs list contains indices (u8 or u16) into Section 22's tile pool.
"""
from PIL import Image
from pal_uni_parser import PALFile, UNIFile
import struct

with open("fs_extracted/0003_0000.PAL", "rb") as f:
    pal = PALFile.parse(f.read())
with open("fs_extracted/0004_0000.UNI", "rb") as f:
    uni = UNIFile.parse(f.read())

s22 = uni.sections[22].data
rgba_pal = pal.palettes[0].to_rgba()

def popcount16(val):
    """Count set bits in a 16-bit value."""
    count = 0
    while val:
        count += val & 1
        val >>= 1
    return count

def decode_tile_8x8(pixel_data, tile_index, bytes_per_tile=32):
    """Decode one 8x8 tile from 4bpp data at given index."""
    off = tile_index * bytes_per_tile
    pixels = []
    for i in range(bytes_per_tile):
        if off + i < len(pixel_data):
            b = pixel_data[off + i]
        else:
            b = 0
        pixels.append((b >> 4) & 0xF)
        pixels.append(b & 0xF)
    return pixels  # 64 palette indices

# Verify bitmask theory
print("=== Bitmask Verification ===")
for ti in range(20):
    td = uni.tile_descriptors[ti]
    # Parse bitmask from header bytes 8-27
    bitmask_values = []
    for j in range(10):
        val = struct.unpack_from("<H", td.header, 8 + j*2)[0]
        bitmask_values.append(val)
    
    total_bits = sum(popcount16(v) for v in bitmask_values)
    
    # Determine tile ref count and type
    refs_bytes = len(td.tile_refs)
    fmt = td.format_byte1
    
    if fmt == 0x0A or fmt == 0x0C:
        ref_count = refs_bytes  # u8 refs
        ref_type = "u8"
    elif fmt == 0x08:
        ref_count = refs_bytes // 2  # u16 refs
        ref_type = "u16"
    elif fmt == 0x01:
        ref_count = 0
        ref_type = "none"
    else:
        ref_count = refs_bytes
        ref_type = "u8?"
    
    match = "OK" if total_bits == ref_count else "MISMATCH"
    print("  Tile %3d: byte1=0x%02X wu=%d hu=%d bitmask_bits=%d refs=%d(%s) %s" % (
        ti, fmt, td.width_units, td.height_units, total_bits, ref_count, ref_type, match))

# Now try rendering some sprites!
def render_sprite(tile_desc, pixel_data, palette_rgba, cols=14, rows=10):
    """Render a sprite by compositing 8x8 tiles according to bitmask."""
    # Parse bitmask
    bitmask_values = []
    for j in range(10):
        val = struct.unpack_from("<H", tile_desc.header, 8 + j*2)[0]
        bitmask_values.append(val)
    
    # Determine ref type
    fmt = tile_desc.format_byte1
    refs = []
    if fmt in (0x0A, 0x0C):
        refs = list(tile_desc.tile_refs)  # u8
    elif fmt == 0x08:
        for j in range(0, len(tile_desc.tile_refs), 2):
            if j + 1 < len(tile_desc.tile_refs):
                refs.append(struct.unpack_from("<H", tile_desc.tile_refs, j)[0])
    
    # Create image
    img_w = cols * 8
    img_h = rows * 8
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))
    
    ref_idx = 0
    for row in range(rows):
        mask = bitmask_values[row] if row < len(bitmask_values) else 0
        for col in range(cols):
            if mask & (1 << col):
                if ref_idx < len(refs):
                    tile_idx = refs[ref_idx]
                    tile_pixels = decode_tile_8x8(pixel_data, tile_idx)
                    for py in range(8):
                        for px in range(8):
                            pi = py * 8 + px
                            color_idx = tile_pixels[pi]
                            x = col * 8 + px
                            y = row * 8 + py
                            img.putpixel((x, y), palette_rgba[color_idx])
                    ref_idx += 1
    
    return img

# Render first 30 sprites
print("\n=== Rendering Sprites ===")
sheet_cols = 6
sheet_rows = 5
sprite_w = 14 * 8  # 112
sprite_h = 10 * 8  # 80
sheet = Image.new("RGBA", (sprite_w * sheet_cols, sprite_h * sheet_rows), (32, 32, 32, 255))

rendered = 0
for ti in range(min(30, len(uni.tile_descriptors))):
    td = uni.tile_descriptors[ti]
    if td.format_byte1 in (0x01,):
        continue
    try:
        img = render_sprite(td, s22, rgba_pal)
        sx = (rendered % sheet_cols) * sprite_w
        sy = (rendered // sheet_cols) * sprite_h
        sheet.paste(img, (sx, sy), img)
        rendered += 1
    except Exception as e:
        print("  Tile %d error: %s" % (ti, e))

sheet.save("sprites_bitmask.png")
print("Saved sprites_bitmask.png (%d sprites)" % rendered)

# Also try with bits going the other direction (high to low)
def render_sprite_v2(tile_desc, pixel_data, palette_rgba, cols=14, rows=10):
    """Try with reversed bit order."""
    bitmask_values = []
    for j in range(10):
        val = struct.unpack_from("<H", tile_desc.header, 8 + j*2)[0]
        bitmask_values.append(val)
    
    fmt = tile_desc.format_byte1
    refs = []
    if fmt in (0x0A, 0x0C):
        refs = list(tile_desc.tile_refs)
    elif fmt == 0x08:
        for j in range(0, len(tile_desc.tile_refs), 2):
            if j + 1 < len(tile_desc.tile_refs):
                refs.append(struct.unpack_from("<H", tile_desc.tile_refs, j)[0])
    
    img_w = cols * 8
    img_h = rows * 8
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))
    
    ref_idx = 0
    for row in range(rows):
        mask = bitmask_values[row] if row < len(bitmask_values) else 0
        for col in range(cols - 1, -1, -1):  # reversed
            if mask & (1 << col):
                if ref_idx < len(refs):
                    tile_idx = refs[ref_idx]
                    tile_pixels = decode_tile_8x8(pixel_data, tile_idx)
                    screen_col = cols - 1 - col
                    for py in range(8):
                        for px in range(8):
                            pi = py * 8 + px
                            color_idx = tile_pixels[pi]
                            x = screen_col * 8 + px
                            y = row * 8 + py
                            img.putpixel((x, y), palette_rgba[color_idx])
                    ref_idx += 1
    return img

sheet2 = Image.new("RGBA", (sprite_w * sheet_cols, sprite_h * sheet_rows), (32, 32, 32, 255))
rendered = 0
for ti in range(min(30, len(uni.tile_descriptors))):
    td = uni.tile_descriptors[ti]
    if td.format_byte1 in (0x01,):
        continue
    try:
        img = render_sprite_v2(td, s22, rgba_pal)
        sx = (rendered % sheet_cols) * sprite_w
        sy = (rendered // sheet_cols) * sprite_h
        sheet2.paste(img, (sx, sy), img)
        rendered += 1
    except Exception as e:
        pass

sheet2.save("sprites_bitmask_v2.png")
print("Saved sprites_bitmask_v2.png (reversed bit order)")

# v3: try cols/rows swapped (10 cols x 14 rows, but only 10 bitmask values...)
# This means maybe the grid is 10 rows with up to 14 columns per row
# which we already did. Let's try more bits per row.
