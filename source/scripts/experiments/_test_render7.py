#!/usr/bin/env python3
"""Refine column-major decoding with nibble order variants."""
from PIL import Image
from pal_uni_parser import PALFile, UNIFile
import struct

with open("fs_extracted/0003_0000.PAL", "rb") as f:
    pal = PALFile.parse(f.read())
with open("fs_extracted/0004_0000.UNI", "rb") as f:
    uni = UNIFile.parse(f.read())

s22 = uni.sections[22].data
rgba_pal = pal.palettes[0].to_rgba()

def get_tile_refs(td):
    fmt = td.format_byte1
    refs = []
    if fmt in (0x0A, 0x0C):
        refs = list(td.tile_refs)
    elif fmt == 0x08:
        for j in range(0, len(td.tile_refs) - 1, 2):
            refs.append(struct.unpack_from("<H", td.tile_refs, j)[0])
    return refs

# Column-major variations
def decode_col_major_hi(data, off):
    """Column-major: 4 bytes per column, hi nibble = top row."""
    grid = [[0]*8 for _ in range(8)]
    for col in range(8):
        for row_byte in range(4):
            b = data[off + col*4 + row_byte] if off + col*4 + row_byte < len(data) else 0
            grid[row_byte*2][col] = (b >> 4) & 0xF
            grid[row_byte*2+1][col] = b & 0xF
    return grid

def decode_col_major_lo(data, off):
    """Column-major: lo nibble first."""
    grid = [[0]*8 for _ in range(8)]
    for col in range(8):
        for row_byte in range(4):
            b = data[off + col*4 + row_byte] if off + col*4 + row_byte < len(data) else 0
            grid[row_byte*2][col] = b & 0xF
            grid[row_byte*2+1][col] = (b >> 4) & 0xF
    return grid

def decode_col_major_rev(data, off):
    """Column-major: reversed column order."""
    grid = [[0]*8 for _ in range(8)]
    for col in range(8):
        actual_col = 7 - col
        for row_byte in range(4):
            b = data[off + col*4 + row_byte] if off + col*4 + row_byte < len(data) else 0
            grid[row_byte*2][actual_col] = (b >> 4) & 0xF
            grid[row_byte*2+1][actual_col] = b & 0xF
    return grid

def decode_halfcol(data, off):
    """2 halves: left 4 cols then right 4 cols, each column-major."""
    grid = [[0]*8 for _ in range(8)]
    for half in range(2):
        for col in range(4):
            actual_col = half * 4 + col
            for row_byte in range(4):
                idx = off + half*16 + col*4 + row_byte
                b = data[idx] if idx < len(data) else 0
                grid[row_byte*2][actual_col] = (b >> 4) & 0xF
                grid[row_byte*2+1][actual_col] = b & 0xF
    return grid

def decode_2byte_rows(data, off):
    """Row-major but 2 bytes per pixel row (8 pixels at 4bpp)? No, 4 bytes. 
    Try: data is stored as rows but with column pairs."""
    grid = [[0]*8 for _ in range(8)]
    for row in range(8):
        for col_pair in range(4):
            b = data[off + row*4 + col_pair] if off + row*4 + col_pair < len(data) else 0
            # Try: each pair of nibbles is for pixels at column positions spaced by 4
            grid[row][col_pair] = (b >> 4) & 0xF
            grid[row][col_pair+4] = b & 0xF
    return grid

decoders = {
    "col_hi": decode_col_major_hi,
    "col_lo": decode_col_major_lo,
    "col_rev": decode_col_major_rev,
    "halfcol": decode_halfcol,
    "spaced_cols": decode_2byte_rows,
}

td = uni.tile_descriptors[1]
wu = td.width_units
hu = td.height_units
refs = get_tile_refs(td)

for name, decoder in decoders.items():
    img_w = wu * 8
    img_h = hu * 8
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))
    
    bitmask = []
    for j in range(min(wu, 10)):
        val = struct.unpack_from("<H", td.header, 8 + j*2)[0]
        bitmask.append(val)
    
    ref_idx = 0
    for col in range(wu):
        mask = bitmask[col] if col < len(bitmask) else 0
        for row in range(hu):
            if mask & (1 << row):
                if ref_idx < len(refs):
                    tile_grid = decoder(s22, refs[ref_idx] * 32)
                    for py in range(8):
                        for px in range(8):
                            ci = tile_grid[py][px]
                            x = col * 8 + px
                            y = row * 8 + py
                            if x < img_w and y < img_h:
                                img.putpixel((x, y), rgba_pal[ci])
                    ref_idx += 1
    
    img_scaled = img.resize((img_w * 3, img_h * 3), Image.NEAREST)
    img_scaled.save("test_v7_%s.png" % name)
    print("Saved test_v7_%s.png" % name)

# Also render a sheet with the best decoder (col_hi) for 30 sprites
print("\nRendering full sheet with col_major_hi...")
sprites = []
for ti in range(min(60, len(uni.tile_descriptors))):
    td = uni.tile_descriptors[ti]
    if td.format_byte1 == 0x01:
        continue
    
    wu = td.width_units
    hu = td.height_units
    refs = get_tile_refs(td)
    
    bitmask = []
    for j in range(min(wu, 10)):
        if 8 + j*2 + 1 < len(td.header):
            val = struct.unpack_from("<H", td.header, 8 + j*2)[0]
        else:
            val = 0
        bitmask.append(val)
    
    img_w = wu * 8
    img_h = hu * 8
    img = Image.new("RGBA", (img_w, img_h), (0, 0, 0, 0))
    
    ref_idx = 0
    for col_idx in range(wu):
        mask = bitmask[col_idx] if col_idx < len(bitmask) else 0
        for row_idx in range(hu):
            if mask & (1 << row_idx):
                if ref_idx < len(refs):
                    tile_grid = decode_col_major_hi(s22, refs[ref_idx] * 32)
                    for py in range(8):
                        for px in range(8):
                            ci = tile_grid[py][px]
                            x = col_idx * 8 + px
                            y = row_idx * 8 + py
                            if x < img_w and y < img_h:
                                img.putpixel((x, y), rgba_pal[ci])
                    ref_idx += 1
    
    sprites.append((ti, img))

# Write sheet
cols_per_row = 10
sprite_slot_w = 96
sprite_slot_h = 128
rows_total = (len(sprites) + cols_per_row - 1) // cols_per_row
sheet = Image.new("RGBA", (cols_per_row * sprite_slot_w, rows_total * sprite_slot_h), (40, 40, 40, 255))
for i, (ti, spr) in enumerate(sprites):
    sx = (i % cols_per_row) * sprite_slot_w
    sy = (i // cols_per_row) * sprite_slot_h
    ox = (sprite_slot_w - spr.width) // 2
    oy = (sprite_slot_h - spr.height) // 2
    sheet.paste(spr, (sx + ox, sy + oy), spr)

sheet.save("sprites_colmajor_sheet.png")
print("Saved sprites_colmajor_sheet.png (%d sprites)" % len(sprites))
