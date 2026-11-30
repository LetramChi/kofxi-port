#!/usr/bin/env python3
"""Test LZSS decompression with 5-bit length field for GRC files."""
import struct
import os
from PIL import Image

def lzss_decompress_5bit(data, max_size, window_size=4096, init_pos=0xFEE):
    """LZSS with 12-bit offset / 4-bit length but min_match=2."""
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
                # Try 11-bit offset / 5-bit length
                offset = b0 | ((b1 & 0xE0) << 3)  # bits 0-7 from b0, bits 8-10 from b1 high
                length = (b1 & 0x1F) + 2  # 5-bit length + 2
                for j in range(length):
                    byte = window[(offset + j) & mask]
                    output.append(byte)
                    window[win_pos] = byte
                    win_pos = (win_pos + 1) & mask
    return bytes(output)


def lzss_standard(data, max_size, init_pos=0xFEE):
    """Standard LZSS: 12-bit offset / 4-bit length / min_match=3."""
    window = bytearray(4096)
    mask = 0xFFF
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


def render_argb4444_twiddled(raw, w, h, out_path):
    """Render ARGB4444 twiddled texture."""
    tw = [0] * max(w, h)
    for i in range(max(w, h)):
        val = 0
        bit = 0
        n = i
        while n > 0:
            val |= (n & 1) << (bit * 2)
            n >>= 1
            bit += 1
        tw[i] = val

    img = Image.new('RGBA', (w, h))
    pix = img.load()
    for y in range(h):
        for x in range(w):
            idx = (tw[x] | (tw[y] << 1))
            off = idx * 2
            if off + 2 <= len(raw):
                val = struct.unpack_from('<H', raw, off)[0]
                a = ((val >> 12) & 0xF) * 17
                r = ((val >> 8) & 0xF) * 17
                g = ((val >> 4) & 0xF) * 17
                b_ = (val & 0xF) * 17
                pix[x, y] = (r, g, b_, a)
    img.save(out_path)
    print(f"  Saved: {out_path}")


def render_rgb565_linear(raw, w, h, out_path):
    """Render RGB565 rectangle (linear) texture."""
    img = Image.new('RGBA', (w, h))
    pix = img.load()
    for y in range(h):
        for x in range(w):
            off = (y * w + x) * 2
            if off + 2 <= len(raw):
                val = struct.unpack_from('<H', raw, off)[0]
                r = ((val >> 11) & 0x1F) * 255 // 31
                g = ((val >> 5) & 0x3F) * 255 // 63
                b_ = (val & 0x1F) * 255 // 31
                pix[x, y] = (r, g, b_, 255)
    img.save(out_path)
    print(f"  Saved: {out_path}")


def render_argb1555_linear(raw, w, h, out_path):
    """Render ARGB1555 rectangle (linear) texture."""
    img = Image.new('RGBA', (w, h))
    pix = img.load()
    for y in range(h):
        for x in range(w):
            off = (y * w + x) * 2
            if off + 2 <= len(raw):
                val = struct.unpack_from('<H', raw, off)[0]
                a = 255 if (val >> 15) else 0
                r = ((val >> 10) & 0x1F) * 255 // 31
                g = ((val >> 5) & 0x1F) * 255 // 31
                b_ = (val & 0x1F) * 255 // 31
                pix[x, y] = (r, g, b_, a)
    img.save(out_path)
    print(f"  Saved: {out_path}")


# ---- Test on all pvrt_direct GRC files ----
os.makedirs('work_kofnw/test_grc_lzss', exist_ok=True)

files = {
    '0190_title_01.grc': (256, 256, 0x02, 0x01, 'ARGB4444', 'TWIDDLED'),
    '0191_title_mozi.grc': (256, 512, 0x00, 0x09, 'ARGB1555', 'RECTANGLE'),
    '0054_now00.grc': (1024, 512, 0x01, 0x09, 'RGB565', 'RECTANGLE'),
}

for fname, (w, h, pix_fmt, data_fmt, pix_name, df_name) in files.items():
    path = f'work_kofnw/fs_extracted/{fname}'
    if not os.path.exists(path):
        print(f"Not found: {path}")
        continue

    with open(path, 'rb') as f:
        data = f.read()

    body = data[16:]
    expected = w * h * 2
    name = os.path.splitext(fname)[0]

    print(f"\n=== {fname} ({w}x{h} {pix_name} {df_name}) ===")

    # Try both LZSS variants
    for variant_name, decomp_func in [
        ('standard', lambda d, sz: lzss_standard(d, sz)),
        ('5bit', lambda d, sz: lzss_decompress_5bit(d, sz)),
    ]:
        raw = decomp_func(body, expected)
        print(f"  {variant_name}: decompressed {len(raw)}/{expected} bytes ({len(raw)/expected*100:.1f}%)")

        if len(raw) < expected:
            raw = raw + b'\x00' * (expected - len(raw))

        base = f'work_kofnw/test_grc_lzss/{name}_{variant_name}'
        if data_fmt == 0x01:  # TWIDDLED
            render_argb4444_twiddled(raw, w, h, base + '_twiddled.png')
        elif data_fmt == 0x09 and pix_fmt == 0x01:  # RGB565 RECTANGLE
            render_rgb565_linear(raw, w, h, base + '_linear.png')
        elif data_fmt == 0x09 and pix_fmt == 0x00:  # ARGB1555 RECTANGLE
            render_argb1555_linear(raw, w, h, base + '_linear.png')

print("\nDone!")
