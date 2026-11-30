#!/usr/bin/env python3
"""Brute-force LZSS ref encoding for GRC files."""
import struct
import os
from PIL import Image

WINDOW_SIZE = 4096
WINDOW_MASK = 0xFFF

def lzss_try(data, max_size, encoding, init_pos=0xFEE, lsb_first=True):
    """Try LZSS with different reference encodings."""
    window = bytearray(WINDOW_SIZE)
    win_pos = init_pos
    output = bytearray()
    pos = 0
    while pos < len(data) and len(output) < max_size:
        flags = data[pos]
        pos += 1
        for bit in range(8):
            if pos >= len(data) or len(output) >= max_size:
                break
            if lsb_first:
                is_lit = flags & (1 << bit)
            else:
                is_lit = flags & (0x80 >> bit)
            if is_lit:
                byte = data[pos]
                pos += 1
                output.append(byte)
                window[win_pos] = byte
                win_pos = (win_pos + 1) & WINDOW_MASK
            else:
                if pos + 1 >= len(data):
                    break
                b0 = data[pos]
                b1 = data[pos + 1]
                pos += 2

                if encoding == 'std':
                    # Standard: b0 + b1[7:4]<<8 = 12-bit offset, b1[3:0]+3 = length
                    offset = b0 | ((b1 & 0xF0) << 4)
                    length = (b1 & 0x0F) + 3
                elif encoding == 'swap_std':
                    # Swapped: b1 + b0[7:4]<<8 = 12-bit offset, b0[3:0]+3 = length
                    offset = b1 | ((b0 & 0xF0) << 4)
                    length = (b0 & 0x0F) + 3
                elif encoding == 'hi5':
                    # 11/5: b0 + b1[7:5]<<8 = 11-bit, b1[4:0]+2 = len
                    offset = b0 | ((b1 & 0xE0) << 3)
                    length = (b1 & 0x1F) + 2
                elif encoding == 'swap_hi5':
                    # Swapped 11/5: b1 + b0[7:5]<<8 = 11-bit, b0[4:0]+2 = len
                    offset = b1 | ((b0 & 0xE0) << 3)
                    length = (b0 & 0x1F) + 2
                elif encoding == 'lo5':
                    # b0[4:0] + b1<<5 = 13-bit, b0[7:5]+2 = len (3-bit)
                    offset = (b0 & 0x1F) | (b1 << 5)
                    offset &= WINDOW_MASK
                    length = ((b0 >> 5) & 0x07) + 2
                elif encoding == 'cont':
                    # Contiguous: b0 = offset high, b1[7:4] = offset low, b1[3:0]+3 = len
                    offset = (b0 << 4) | ((b1 >> 4) & 0x0F)
                    length = (b1 & 0x0F) + 3
                elif encoding == 'cont_swap':
                    # b1[7:4] from b0 low, b0 from b1 ... too many combos
                    offset = ((b0 & 0x0F) << 8) | b1
                    length = ((b0 >> 4) & 0x0F) + 3
                else:
                    break

                for j in range(length):
                    byte = window[(offset + j) & WINDOW_MASK]
                    output.append(byte)
                    window[win_pos] = byte
                    win_pos = (win_pos + 1) & WINDOW_MASK
    return bytes(output)


with open('work_kofnw/fs_extracted/0190_title_01.grc', 'rb') as f:
    data = f.read()

body = data[16:]
expected = 256 * 256 * 2

print(f"Input: {len(body)} bytes, expected output: {expected}")
print()

for enc in ['std', 'swap_std', 'hi5', 'swap_hi5', 'lo5', 'cont', 'cont_swap']:
    for lsb in [True, False]:
        for init in [0xFEE, 0x000]:
            result = lzss_try(body, expected, enc, init_pos=init, lsb_first=lsb)
            pct = len(result) / expected * 100
            flag = 'LSB' if lsb else 'MSB'
            if 99 < pct <= 101:
                marker = ' <== EXACT!'
            elif 90 < pct < 100:
                marker = ' <-- close'
            else:
                marker = ''
            if pct > 85 or marker:
                print(f"  {enc:12s} {flag} init={init:#05x}: {len(result):>8d} ({pct:5.1f}%){marker}")

# After finding best, render it
print("\n\nRendering best candidates...")

outdir = 'work_kofnw/test_grc_enc'
os.makedirs(outdir, exist_ok=True)

candidates = [
    ('std', True, 0xFEE),
    ('swap_std', True, 0xFEE),
    ('swap_std', False, 0xFEE),
    ('hi5', True, 0xFEE),
    ('swap_hi5', True, 0xFEE),
    ('swap_hi5', False, 0xFEE),
    ('cont', True, 0xFEE),
    ('cont_swap', True, 0xFEE),
]

tw = [0] * 256
for i in range(256):
    val = 0
    bit = 0
    n = i
    while n > 0:
        val |= (n & 1) << (bit * 2)
        n >>= 1
        bit += 1
    tw[i] = val

for enc, lsb, init in candidates:
    raw = lzss_try(body, expected, enc, init_pos=init, lsb_first=lsb)
    if len(raw) < expected:
        raw = raw + b'\x00' * (expected - len(raw))
    raw = raw[:expected]

    flag = 'lsb' if lsb else 'msb'
    name = f'title01_{enc}_{flag}'

    # ARGB4444 twiddled
    img = Image.new('RGBA', (256, 256))
    pix = img.load()
    for y in range(256):
        for x in range(256):
            idx = (tw[x] | (tw[y] << 1))
            off = idx * 2
            if off + 2 <= len(raw):
                val = struct.unpack_from('<H', raw, off)[0]
                a = ((val >> 12) & 0xF) * 17
                r = ((val >> 8) & 0xF) * 17
                g = ((val >> 4) & 0xF) * 17
                b = (val & 0xF) * 17
                pix[x, y] = (r, g, b, a)
    img.save(os.path.join(outdir, name + '_argb4444_tw.png'))

print("Done rendering!")
