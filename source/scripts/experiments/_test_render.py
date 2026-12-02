#!/usr/bin/env python3
"""Try different rendering approaches for the 4bpp pixel data."""
import struct
from PIL import Image
from pal_uni_parser import PALFile, UNIFile

# Load data
with open("fs_extracted/0003_0000.PAL", "rb") as f:
    pal = PALFile.parse(f.read())
with open("fs_extracted/0004_0000.UNI", "rb") as f:
    uni = UNIFile.parse(f.read())

s22 = uni.sections[22].data
rgba_pal = pal.palettes[0].to_rgba()

def decode_4bpp(data, nibble_order="hi_first"):
    """Decode 4bpp data to list of palette indices."""
    indices = []
    for byte in data:
        if nibble_order == "hi_first":
            indices.append((byte >> 4) & 0xF)
            indices.append(byte & 0xF)
        else:
            indices.append(byte & 0xF)
            indices.append((byte >> 4) & 0xF)
    return indices

# Try various linear widths
for width in [64, 128, 160, 192, 256, 320, 384, 512]:
    indices = decode_4bpp(s22[:width*256//2])
    img = Image.new("RGBA", (width, 256))
    for y in range(256):
        for x in range(width):
            idx = y * width + x
            if idx < len(indices):
                img.putpixel((x, y), rgba_pal[indices[idx]])
    img.save("test_w%d.png" % width)
    print("Saved test_w%d.png" % width)

# Try tiled 8x8 arrangement
for sheet_w_tiles in [8, 16, 32]:
    tile_w, tile_h = 8, 8
    sheet_w = sheet_w_tiles * tile_w
    pixels_per_tile = tile_w * tile_h
    bytes_per_tile = pixels_per_tile // 2  # 4bpp = 32 bytes per 8x8 tile
    total_tiles = len(s22) // bytes_per_tile
    tiles_to_show = min(total_tiles, sheet_w_tiles * 64)
    sheet_h_tiles = (tiles_to_show + sheet_w_tiles - 1) // sheet_w_tiles
    sheet_h = sheet_h_tiles * tile_h

    img = Image.new("RGBA", (sheet_w, min(sheet_h, 512)))
    for t in range(min(tiles_to_show, sheet_w_tiles * (512 // tile_h))):
        tx = (t % sheet_w_tiles) * tile_w
        ty = (t // sheet_w_tiles) * tile_h
        if ty + tile_h > 512:
            break
        tile_data = s22[t * bytes_per_tile:(t + 1) * bytes_per_tile]
        indices = decode_4bpp(tile_data)
        for py in range(tile_h):
            for px in range(tile_w):
                pi = py * tile_w + px
                if pi < len(indices):
                    img.putpixel((tx + px, ty + py), rgba_pal[indices[pi]])
    img.save("test_tiled_%dx8.png" % sheet_w_tiles)
    print("Saved test_tiled_%dx8.png (8x8 tiles, %d tiles wide)" % (sheet_w_tiles, sheet_w_tiles))

# Low nibble first variants
for width in [128, 256]:
    indices = decode_4bpp(s22[:width*256//2], "lo_first")
    img = Image.new("RGBA", (width, 256))
    for y in range(256):
        for x in range(width):
            idx = y * width + x
            if idx < len(indices):
                img.putpixel((x, y), rgba_pal[indices[idx]])
    img.save("test_w%d_lo.png" % width)
    print("Saved test_w%d_lo.png (lo nibble first)" % width)

print("\nDone! Check the test images.")
