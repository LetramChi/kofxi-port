#!/usr/bin/env python3
"""
Fixed sprite rendering: swap axis and fix bitmask interpretation.
The bitmask rows correspond to COLUMNS and bits correspond to ROWS.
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

def decode_tile_8x8(pixel_data, tile_index, bytes_per_tile=32):
    """Decode one 8x8 tile at given index."""
    off = tile_index * bytes_per_tile
    pixels = []
    for i in range(bytes_per_tile):
        b = pixel_data[off] if off < len(pixel_data) else 0
        pixels.append((b >> 4) & 0xF)
        pixels.append(b & 0xF)
        off += 1
    return pixels

def get_tile_refs(tile_desc):
    """Extract tile ref indices from descriptor."""
    fmt = tile_desc.format_byte1
    refs = []
    if fmt in (0x0A, 0x0C):
        refs = list(tile_desc.tile_refs)
    elif fmt == 0x08:
        for j in range(0, len(tile_desc.tile_refs) - 1, 2):
            refs.append(struct.unpack_from("<H", tile_desc.tile_refs, j)[0])
    return refs

def render_sprite_fixed(tile_desc, pixel_data, palette_rgba):
    """
    Render sprite with corrected orientation.
    Bitmask u16[i] = column i's row occupancy.
    width_units = number of bitmask u16s (columns of tiles)
    height_units = max bits (rows) per column
    """
    wu = tile_desc.width_units   # e.g. 10
    hu = tile_desc.height_units  # e.g. 14
    
    # Parse bitmask (wu u16 values)
    bitmask = []
    for j in range(min(wu, 10)):
        if 8 + j*2 + 1 < len(tile_desc.header):
            val = struct.unpack_from("<H", tile_desc.header, 8 + j*2)[0]
        else:
            val = 0
        bitmask.append(val)
    
    refs = get_tile_refs(tile_desc)
    
    # Image: width = hu*8 (columns), height = wu*8 (rows)
    # Wait, if each bitmask u16 is a COLUMN and bits are ROW positions:
    # img width = wu * 8 = 80  (wu=10 bitmask entries = 10 tile columns)
    # img height = hu * 8 = 112 (hu=14 max rows)
    
    # Try: bitmask[col] has bits set for rows where tiles exist
    img_w = wu * 8   # 80 for wu=10
    img_h = hu * 8   # 112 for hu=14
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))
    
    ref_idx = 0
    for col in range(wu):
        mask = bitmask[col] if col < len(bitmask) else 0
        for row in range(hu):
            if mask & (1 << row):
                if ref_idx < len(refs):
                    tile_pixels = decode_tile_8x8(pixel_data, refs[ref_idx])
                    for py in range(8):
                        for px in range(8):
                            pi = py * 8 + px
                            color_idx = tile_pixels[pi]
                            x = col * 8 + px
                            y = row * 8 + py
                            if x < img_w and y < img_h:
                                img.putpixel((x, y), palette_rgba[color_idx])
                    ref_idx += 1
    return img

# Render first 60 tile descriptors as a sheet
sprites = []
for ti in range(min(60, len(uni.tile_descriptors))):
    td = uni.tile_descriptors[ti]
    if td.format_byte1 == 0x01:
        continue
    try:
        img = render_sprite_fixed(td, s22, rgba_pal)
        sprites.append((ti, img))
    except Exception as e:
        pass

# Create sheet
cols = 6
rows_per_page = 5
sprite_w = 112  # max expected
sprite_h = 120  # max expected
sheet_w = cols * sprite_w
sheet_h = rows_per_page * sprite_h

# Multiple sheets if needed
sheet_idx = 0
for page_start in range(0, len(sprites), cols * rows_per_page):
    page_sprites = sprites[page_start:page_start + cols * rows_per_page]
    sheet = Image.new("RGBA", (sheet_w, sheet_h), (32, 32, 32, 255))
    for i, (ti, img) in enumerate(page_sprites):
        sx = (i % cols) * sprite_w
        sy = (i // cols) * sprite_h
        # Center sprite in slot
        ox = (sprite_w - img.width) // 2
        oy = (sprite_h - img.height) // 2
        sheet.paste(img, (sx + ox, sy + oy), img)
    sheet.save("sprites_fixed_%d.png" % sheet_idx)
    print("Saved sprites_fixed_%d.png (%d sprites)" % (sheet_idx, len(page_sprites)))
    sheet_idx += 1

# Also try the exact opposite: bitmask row = pixel row, bits = pixel columns
def render_sprite_v3(tile_desc, pixel_data, palette_rgba):
    """bitmask row = tile row, bits = tile columns (standard orientation)"""
    wu = tile_desc.width_units
    hu = tile_desc.height_units
    
    bitmask = []
    for j in range(min(wu, 10)):
        if 8 + j*2 + 1 < len(tile_desc.header):
            val = struct.unpack_from("<H", tile_desc.header, 8 + j*2)[0]
        else:
            val = 0
        bitmask.append(val)
    
    refs = get_tile_refs(tile_desc)
    
    # Standard: bitmask has wu rows, hu columns
    # Image: width=hu*8, height=wu*8
    img_w = hu * 8
    img_h = wu * 8
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))
    
    ref_idx = 0
    for row in range(wu):
        mask = bitmask[row] if row < len(bitmask) else 0
        for col in range(hu):
            if mask & (1 << col):
                if ref_idx < len(refs):
                    tile_pixels = decode_tile_8x8(pixel_data, refs[ref_idx])
                    for py in range(8):
                        for px in range(8):
                            pi = py * 8 + px
                            color_idx = tile_pixels[pi]
                            x = col * 8 + px
                            y = row * 8 + py
                            if x < img_w and y < img_h:
                                img.putpixel((x, y), palette_rgba[color_idx])
                    ref_idx += 1
    return img

sprites_v3 = []
for ti in range(min(60, len(uni.tile_descriptors))):
    td = uni.tile_descriptors[ti]
    if td.format_byte1 == 0x01:
        continue
    try:
        img = render_sprite_v3(td, s22, rgba_pal)
        sprites_v3.append((ti, img))
    except:
        pass

sheet_idx = 0
for page_start in range(0, len(sprites_v3), cols * rows_per_page):
    page_sprites = sprites_v3[page_start:page_start + cols * rows_per_page]
    sheet = Image.new("RGBA", (sheet_w, sheet_h), (32, 32, 32, 255))
    for i, (ti, img) in enumerate(page_sprites):
        sx = (i % cols) * sprite_w
        sy = (i // cols) * sprite_h
        ox = (sprite_w - img.width) // 2
        oy = (sprite_h - img.height) // 2
        sheet.paste(img, (sx + ox, sy + oy), img)
    sheet.save("sprites_v3_%d.png" % sheet_idx)
    print("Saved sprites_v3_%d.png" % sheet_idx)
    sheet_idx += 1
