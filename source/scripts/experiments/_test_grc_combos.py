#!/usr/bin/env python3
"""Try all possible pixel format / layout combos on LZSS-decompressed GRC data."""
import struct
import os
from PIL import Image

def lzss_decompress_11_5(data, max_size, window_size=2048, init_pos=0x7DE):
    """LZSS: 11-bit offset / 5-bit length / min_match=2, window=2048."""
    mask = window_size - 1
    window = bytearray(window_size)
    win_pos = init_pos
    output = bytearray()
    pos = 0
    while pos < len(data) and len(output) < max_size:
        flags = data[pos]
        pos += 1
        for bit in range(8):
            if pos >= len(data) or len(output) >= max_size:
                break
            if flags & (1 << bit):
                byte = data[pos]
                pos += 1
                output.append(byte)
                window[win_pos] = byte
                win_pos = (win_pos + 1) & mask
            else:
                if pos + 1 >= len(data):
                    break
                b0 = data[pos]
                b1 = data[pos + 1]
                pos += 2
                offset = b0 | ((b1 & 0xE0) << 3)
                length = (b1 & 0x1F) + 2
                for j in range(length):
                    byte = window[(offset + j) & mask]
                    output.append(byte)
                    window[win_pos] = byte
                    win_pos = (win_pos + 1) & mask
    return bytes(output)


def lzss_decompress_12_4(data, max_size, init_pos=0xFEE):
    """Standard LZSS: 12-bit offset / 4-bit length / min_match=3, window=4096."""
    mask = 0xFFF
    window = bytearray(4096)
    win_pos = init_pos
    output = bytearray()
    pos = 0
    while pos < len(data) and len(output) < max_size:
        flags = data[pos]
        pos += 1
        for bit in range(8):
            if pos >= len(data) or len(output) >= max_size:
                break
            if flags & (1 << bit):
                byte = data[pos]
                pos += 1
                output.append(byte)
                window[win_pos] = byte
                win_pos = (win_pos + 1) & mask
            else:
                if pos + 1 >= len(data):
                    break
                b0 = data[pos]
                b1 = data[pos + 1]
                pos += 2
                offset = b0 | ((b1 & 0xF0) << 4)
                length = (b1 & 0x0F) + 3
                for j in range(length):
                    byte = window[(offset + j) & mask]
                    output.append(byte)
                    window[win_pos] = byte
                    win_pos = (win_pos + 1) & mask
    return bytes(output)


def build_twiddle(size):
    tw = [0] * size
    for i in range(size):
        val = 0
        bit = 0
        n = i
        while n > 0:
            val |= (n & 1) << (bit * 2)
            n >>= 1
            bit += 1
        tw[i] = val
    return tw


def decode_pixel(val, fmt):
    if fmt == 'ARGB4444':
        a = ((val >> 12) & 0xF) * 17
        r = ((val >> 8) & 0xF) * 17
        g = ((val >> 4) & 0xF) * 17
        b = (val & 0xF) * 17
        return (r, g, b, a)
    elif fmt == 'RGB565':
        r = ((val >> 11) & 0x1F) * 255 // 31
        g = ((val >> 5) & 0x3F) * 255 // 63
        b = (val & 0x1F) * 255 // 31
        return (r, g, b, 255)
    elif fmt == 'ARGB1555':
        a = 255 if (val >> 15) else 0
        r = ((val >> 10) & 0x1F) * 255 // 31
        g = ((val >> 5) & 0x1F) * 255 // 31
        b = (val & 0x1F) * 255 // 31
        return (r, g, b, a)
    return (0, 0, 0, 255)


def render_all_combos(raw, w, h, name, outdir):
    tw = build_twiddle(max(w, h))

    for pf in ['ARGB4444', 'RGB565', 'ARGB1555']:
        # Linear
        img = Image.new('RGBA', (w, h))
        pix = img.load()
        for y in range(h):
            for x in range(w):
                off = (y * w + x) * 2
                if off + 2 <= len(raw):
                    val = struct.unpack_from('<H', raw, off)[0]
                    pix[x, y] = decode_pixel(val, pf)
        path = os.path.join(outdir, f'{name}_{pf}_linear.png')
        img.save(path)

        # Twiddled (X-even/Y-odd for 16-bit)
        if w == h:  # Twiddle only works for square textures
            img2 = Image.new('RGBA', (w, h))
            pix2 = img2.load()
            for y in range(h):
                for x in range(w):
                    idx = (tw[x] | (tw[y] << 1))
                    off = idx * 2
                    if off + 2 <= len(raw):
                        val = struct.unpack_from('<H', raw, off)[0]
                        pix2[x, y] = decode_pixel(val, pf)
            path2 = os.path.join(outdir, f'{name}_{pf}_twiddled.png')
            img2.save(path2)

    print(f"  Rendered all combos for {name}")


# ==== Test title_01.grc ====
outdir = 'work_kofnw/test_grc_combos'
os.makedirs(outdir, exist_ok=True)

with open('work_kofnw/fs_extracted/0190_title_01.grc', 'rb') as f:
    data = f.read()

body = data[16:]
expected = 256 * 256 * 2

# Test with MULTIPLE LZSS variants
for vname, vfunc in [
    ('lzss11_5_w2048', lambda d, s: lzss_decompress_11_5(d, s, window_size=2048, init_pos=0x7DE)),
    ('lzss11_5_w4096', lambda d, s: lzss_decompress_11_5(d, s, window_size=4096, init_pos=0xFEE)),
    ('lzss12_4', lambda d, s: lzss_decompress_12_4(d, s)),
]:
    raw = vfunc(body, expected)
    if len(raw) < expected:
        raw = raw + b'\x00' * (expected - len(raw))
    print(f"\n{vname}: {len(raw)} bytes")
    render_all_combos(raw[:expected], 256, 256, f'title01_{vname}', outdir)

print("\nDone!")
