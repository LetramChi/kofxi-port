#!/usr/bin/env python3
"""Try twiddled/Morton pixel arrangement for PVR2 sprite data."""
from PIL import Image
from pal_uni_parser import PALFile, UNIFile

with open("fs_extracted/0003_0000.PAL", "rb") as f:
    pal = PALFile.parse(f.read())
with open("fs_extracted/0004_0000.UNI", "rb") as f:
    uni = UNIFile.parse(f.read())

s22 = uni.sections[22].data
rgba_pal = pal.palettes[0].to_rgba()

def decode_4bpp_bytes(data):
    """Decode 4bpp byte data to palette indices."""
    indices = []
    for b in data:
        indices.append((b >> 4) & 0xF)
        indices.append(b & 0xF)
    return indices

def morton_xy(idx, size):
    """De-interleave a Morton/Z-order index into (x, y)."""
    x, y = 0, 0
    bit = 0
    while (1 << bit) < size:
        x |= ((idx >> (2 * bit)) & 1) << bit
        y |= ((idx >> (2 * bit + 1)) & 1) << bit
        bit += 1
    return x, y

# Approach 1: 8x8 tiles with twiddled pixels within each tile
for tile_size in [8, 16]:
    bytes_per_tile = (tile_size * tile_size) // 2
    total_tiles = len(s22) // bytes_per_tile
    tiles_wide = 16 if tile_size == 8 else 8
    tiles_to_show = min(total_tiles, tiles_wide * 64)
    img_w = tiles_wide * tile_size
    img_h = min((tiles_to_show // tiles_wide + 1) * tile_size, 512)
    
    img = Image.new("RGBA", (img_w, img_h))
    for t in range(tiles_to_show):
        tx = (t % tiles_wide) * tile_size
        ty = (t // tiles_wide) * tile_size
        if ty + tile_size > img_h:
            break
        tile_data = s22[t * bytes_per_tile:(t+1) * bytes_per_tile]
        indices = decode_4bpp_bytes(tile_data)
        # Twiddled: use Morton order
        for pi in range(min(len(indices), tile_size * tile_size)):
            mx, my = morton_xy(pi, tile_size)
            if mx < tile_size and my < tile_size:
                img.putpixel((tx + mx, ty + my), rgba_pal[indices[pi]])
    img.save("test_twiddled_%d.png" % tile_size)
    print("Saved test_twiddled_%d.png" % tile_size)

# Approach 2: Linear tiles (no twiddle) at 8x8, but skip leading zeros
non_zero_start = 0
for i, b in enumerate(s22):
    if b != 0:
        non_zero_start = i
        break

print("First non-zero byte at offset %d (0x%X)" % (non_zero_start, non_zero_start))

# Render from first non-zero, trying various widths
for width in [64, 80, 96, 128, 160, 256]:
    height = 256
    bpr = width // 2
    data_slice = s22[non_zero_start:non_zero_start + bpr * height]
    indices = decode_4bpp_bytes(data_slice)
    img = Image.new("RGBA", (width, height))
    for y in range(height):
        for x in range(width):
            pi = y * width + x
            if pi < len(indices):
                img.putpixel((x, y), rgba_pal[indices[pi]])
    img.save("test_skip0_w%d.png" % width)
    print("Saved test_skip0_w%d.png" % width)

# Approach 3: Use tile descriptors' width_units / height_units to determine sprite size
# All tiles have width_units=0x0A=10, height_units=0x0E=14
# If units are 8px: 80x112 pixels
# Render first sprite at 80px wide as linear 4bpp
tile0 = uni.tile_descriptors[0]
sprite_w = tile0.width_units * 8  # 80
sprite_h = tile0.height_units * 8  # 112
bpr = sprite_w // 2  # 40 bytes per row
sprite_bytes = bpr * sprite_h
print("\nSprite size: %dx%d, %d bytes per sprite" % (sprite_w, sprite_h, sprite_bytes))

# Try rendering first few sprites linearly from section 22
for sprite_idx in range(5):
    offset = sprite_idx * sprite_bytes
    data_slice = s22[offset:offset + sprite_bytes]
    indices = decode_4bpp_bytes(data_slice)
    img = Image.new("RGBA", (sprite_w, sprite_h))
    for y in range(sprite_h):
        for x in range(sprite_w):
            pi = y * sprite_w + x
            if pi < len(indices):
                img.putpixel((x, y), rgba_pal[indices[pi]])
    img.save("test_sprite_%d.png" % sprite_idx)
    print("Saved test_sprite_%d.png" % sprite_idx)

# Also try twiddled within each 80x112 sprite
for sprite_idx in range(3):
    offset = sprite_idx * sprite_bytes
    data_slice = s22[offset:offset + sprite_bytes]
    indices = decode_4bpp_bytes(data_slice)
    img = Image.new("RGBA", (sprite_w, sprite_h))
    for pi in range(min(len(indices), sprite_w * sprite_h)):
        # Try Morton for rectangular sprite (use smaller dim)
        x, y = 0, 0
        idx_temp = pi
        bit = 0
        while (1 << bit) < max(sprite_w, sprite_h):
            x |= ((idx_temp >> (2 * bit)) & 1) << bit
            y |= ((idx_temp >> (2 * bit + 1)) & 1) << bit
            bit += 1
        if x < sprite_w and y < sprite_h:
            img.putpixel((x, y), rgba_pal[indices[pi]])
    img.save("test_sprite_twid_%d.png" % sprite_idx)
    print("Saved test_sprite_twid_%d.png" % sprite_idx)

print("\nDone!")
