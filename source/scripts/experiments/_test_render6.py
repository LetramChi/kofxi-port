#!/usr/bin/env python3
"""Fix internal 8x8 tile pixel ordering to remove striping."""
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

# Different 8x8 tile decoding methods
def decode_chunky(data, off):
    """Standard chunky: byte = 2 pixels (hi, lo), row-major."""
    grid = [[0]*8 for _ in range(8)]
    for row in range(8):
        for col_byte in range(4):
            b = data[off + row*4 + col_byte] if off + row*4 + col_byte < len(data) else 0
            grid[row][col_byte*2] = (b >> 4) & 0xF
            grid[row][col_byte*2 + 1] = b & 0xF
    return grid

def decode_chunky_lo_first(data, off):
    """Chunky but lo nibble first."""
    grid = [[0]*8 for _ in range(8)]
    for row in range(8):
        for col_byte in range(4):
            b = data[off + row*4 + col_byte] if off + row*4 + col_byte < len(data) else 0
            grid[row][col_byte*2] = b & 0xF
            grid[row][col_byte*2 + 1] = (b >> 4) & 0xF
    return grid

def decode_planar(data, off):
    """4bpp planar: 4 bitplanes each 8 bytes (1 bit per pixel)."""
    grid = [[0]*8 for _ in range(8)]
    for plane in range(4):
        for row in range(8):
            byte_val = data[off + plane*8 + row] if off + plane*8 + row < len(data) else 0
            for col in range(8):
                if byte_val & (1 << (7 - col)):
                    grid[row][col] |= (1 << plane)
    return grid

def decode_planar_interleaved(data, off):
    """SNES-style: planes 0,1 interleaved by row, then planes 2,3."""
    grid = [[0]*8 for _ in range(8)]
    for row in range(8):
        b0 = data[off + row*2] if off + row*2 < len(data) else 0
        b1 = data[off + row*2 + 1] if off + row*2 + 1 < len(data) else 0
        b2 = data[off + 16 + row*2] if off + 16 + row*2 < len(data) else 0
        b3 = data[off + 16 + row*2 + 1] if off + 16 + row*2 + 1 < len(data) else 0
        for col in range(8):
            bit = 7 - col
            val = 0
            if b0 & (1 << bit): val |= 1
            if b1 & (1 << bit): val |= 2
            if b2 & (1 << bit): val |= 4
            if b3 & (1 << bit): val |= 8
            grid[row][col] = val
    return grid

def decode_interleave_rows(data, off, order):
    """Chunky with reordered rows."""
    grid = [[0]*8 for _ in range(8)]
    for dest_row, src_row in enumerate(order):
        for col_byte in range(4):
            b = data[off + src_row*4 + col_byte] if off + src_row*4 + col_byte < len(data) else 0
            grid[dest_row][col_byte*2] = (b >> 4) & 0xF
            grid[dest_row][col_byte*2 + 1] = b & 0xF
    return grid

def decode_column_major(data, off):
    """4bpp column-major: columns first, then rows."""
    grid = [[0]*8 for _ in range(8)]
    for col in range(8):
        for row_byte in range(4):
            b = data[off + col*4 + row_byte] if off + col*4 + row_byte < len(data) else 0
            grid[row_byte*2][col] = (b >> 4) & 0xF
            grid[row_byte*2+1][col] = b & 0xF
    return grid

# Use tile descriptor 1 (has visible data) to test all decoders
td = uni.tile_descriptors[1]
wu = td.width_units
hu = td.height_units
refs = get_tile_refs(td)

decoders = {
    "chunky": decode_chunky,
    "chunky_lo": decode_chunky_lo_first,
    "planar": decode_planar,
    "planar_inter": decode_planar_interleaved,
    "col_major": decode_column_major,
    "rows_0426_1537": lambda d,o: decode_interleave_rows(d, o, [0,4,2,6,1,5,3,7]),
    "rows_0213_4657": lambda d,o: decode_interleave_rows(d, o, [0,2,1,3,4,6,5,7]),
    "rows_even_odd": lambda d,o: decode_interleave_rows(d, o, [0,2,4,6,1,3,5,7]),
}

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
    img_scaled.save("test_decode_%s.png" % name)
    print("Saved test_decode_%s.png" % name)

print("Done!")
