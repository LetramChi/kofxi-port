#!/usr/bin/env python3
"""Try power-of-2 twiddled textures and hybrid approaches."""
from PIL import Image
from pal_uni_parser import PALFile, UNIFile

with open("fs_extracted/0003_0000.PAL", "rb") as f:
    pal = PALFile.parse(f.read())
with open("fs_extracted/0004_0000.UNI", "rb") as f:
    uni = UNIFile.parse(f.read())

s22 = uni.sections[22].data
rgba_pal = pal.palettes[0].to_rgba()

def decode_nibbles(data):
    out = []
    for b in data:
        out.append((b >> 4) & 0xF)
        out.append(b & 0xF)
    return out

def morton_decode(idx, w_bits, h_bits):
    """Decode Morton index for rectangular texture."""
    x, y = 0, 0
    max_bits = max(w_bits, h_bits)
    for bit in range(max_bits):
        if bit < w_bits:
            x |= ((idx >> (bit + min(bit, h_bits))) & 1) << bit
        if bit < h_bits:
            y |= ((idx >> (bit + min(bit + 1, w_bits))) & 1) << bit
    return x, y

def de_twiddle_square(data_4bpp, size):
    """De-twiddle a square PVR2 texture."""
    total_pixels = size * size
    total_bytes = total_pixels // 2
    if len(data_4bpp) < total_bytes:
        data_4bpp = data_4bpp + b'\x00' * (total_bytes - len(data_4bpp))
    indices = decode_nibbles(data_4bpp[:total_bytes])
    
    img = Image.new("RGBA", (size, size))
    for pi in range(total_pixels):
        # Standard PVR2 twiddle: interleave x and y bits
        x, y = 0, 0
        temp = pi
        bit = 0
        while temp > 0 or bit == 0:
            x |= (temp & 1) << bit
            temp >>= 1
            y |= (temp & 1) << bit
            temp >>= 1
            bit += 1
            if bit > 10:
                break
        if x < size and y < size and pi < len(indices):
            img.putpixel((x, y), rgba_pal[indices[pi]])
    return img

# Try square twiddled textures at various sizes
for tex_size in [32, 64, 128, 256]:
    bytes_per_tex = (tex_size * tex_size) // 2
    # Render first 4 textures
    cols = 4
    rows = 2
    sheet = Image.new("RGBA", (tex_size * cols, tex_size * rows))
    for t in range(cols * rows):
        offset = t * bytes_per_tex
        if offset + bytes_per_tex > len(s22):
            break
        img = de_twiddle_square(s22[offset:offset+bytes_per_tex], tex_size)
        tx = (t % cols) * tex_size
        ty = (t // cols) * tex_size
        sheet.paste(img, (tx, ty))
    sheet.save("test_pvr_%d.png" % tex_size)
    print("Saved test_pvr_%d.png" % tex_size)

# Approach: hybrid - 8x8 tiles with LINEAR pixels, tiles in TWIDDLED order
# within a larger texture (e.g., 128x128 total = 16x16 grid of 8x8 tiles)
for tex_tiles in [8, 16]:
    tex_size = tex_tiles * 8
    bytes_per_tile = 32  # 8*8/2
    total_tiles_in_tex = tex_tiles * tex_tiles
    bytes_per_tex = total_tiles_in_tex * bytes_per_tile
    
    cols = 4
    rows = 2
    sheet = Image.new("RGBA", (tex_size * cols, tex_size * rows))
    for t_idx in range(cols * rows):
        tex_offset = t_idx * bytes_per_tex
        if tex_offset + bytes_per_tex > len(s22):
            break
        img = Image.new("RGBA", (tex_size, tex_size))
        for tile_i in range(total_tiles_in_tex):
            tile_data = s22[tex_offset + tile_i * bytes_per_tile:tex_offset + (tile_i+1) * bytes_per_tile]
            nibs = decode_nibbles(tile_data)
            # Tile position: twiddled
            tx_t, ty_t = 0, 0
            temp = tile_i
            bit = 0
            while temp > 0 or bit == 0:
                tx_t |= (temp & 1) << bit
                temp >>= 1
                ty_t |= (temp & 1) << bit
                temp >>= 1
                bit += 1
                if bit > 8:
                    break
            px = tx_t * 8
            py = ty_t * 8
            if px + 8 <= tex_size and py + 8 <= tex_size:
                for yi in range(8):
                    for xi in range(8):
                        pi = yi * 8 + xi
                        if pi < len(nibs):
                            img.putpixel((px + xi, py + yi), rgba_pal[nibs[pi]])
        
        sheet.paste(img, ((t_idx % cols) * tex_size, (t_idx // cols) * tex_size))
    
    sheet.save("test_hybrid_%d.png" % tex_tiles)
    print("Saved test_hybrid_%d.png (%dx%d tex, 8x8 tiles in twiddled order)" % (tex_tiles, tex_size, tex_size))

# Also try: tiles in linear order but PIXELS within tiles in twiddled order
for tex_tiles in [16]:
    tex_size = tex_tiles * 8
    bytes_per_tile = 32
    total_tiles = tex_tiles * tex_tiles
    bytes_per_tex = total_tiles * bytes_per_tile
    
    cols = 4
    rows = 2
    sheet = Image.new("RGBA", (tex_size * cols, tex_size * rows))
    for t_idx in range(cols * rows):
        tex_offset = t_idx * bytes_per_tex
        if tex_offset + bytes_per_tex > len(s22):
            break
        img = Image.new("RGBA", (tex_size, tex_size))
        for tile_i in range(total_tiles):
            tile_data = s22[tex_offset + tile_i * bytes_per_tile:tex_offset + (tile_i+1) * bytes_per_tile]
            nibs = decode_nibbles(tile_data)
            # Linear tile position
            tx_t = (tile_i % tex_tiles) * 8
            ty_t = (tile_i // tex_tiles) * 8
            # Pixels within tile: twiddled
            for pi in range(min(len(nibs), 64)):
                px, py = 0, 0
                temp = pi
                bit = 0
                while temp > 0 or bit == 0:
                    px |= (temp & 1) << bit
                    temp >>= 1
                    py |= (temp & 1) << bit
                    temp >>= 1
                    bit += 1
                    if bit > 4:
                        break
                if tx_t + px < tex_size and ty_t + py < tex_size:
                    img.putpixel((tx_t + px, ty_t + py), rgba_pal[nibs[pi]])
        
        sheet.paste(img, ((t_idx % cols) * tex_size, (t_idx // cols) * tex_size))
    
    sheet.save("test_hybrid2_%d.png" % tex_tiles)
    print("Saved test_hybrid2_%d.png (tiles linear, pixels twiddled)" % tex_tiles)

print("\nDone!")
