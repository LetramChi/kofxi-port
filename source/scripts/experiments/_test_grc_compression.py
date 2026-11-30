#!/usr/bin/env python3
"""Test various compression methods on GRC PVRT-direct files."""
import zlib
import struct
import sys
import os

def test_file(path):
    with open(path, 'rb') as f:
        data = f.read()

    name = os.path.basename(path)
    body = data[16:]  # After PVRT header
    pix_fmt = data[8]
    data_fmt = data[9]
    w = struct.unpack_from('<H', data, 12)[0]
    h = struct.unpack_from('<H', data, 14)[0]
    expected = w * h * 2

    print(f"=== {name} ({w}x{h}, pix={pix_fmt:#04x}, dfmt={data_fmt:#04x}) ===")
    print(f"  body={len(body)}, expected_raw={expected}, ratio={expected/len(body):.2f}x")

    # Test zlib
    for off in range(16):
        try:
            result = zlib.decompress(body[off:], -15)
            print(f"  zlib raw deflate @+{off}: {len(result)} bytes!")
            return
        except:
            pass
        try:
            result = zlib.decompress(body[off:])
            print(f"  zlib @+{off}: {len(result)} bytes!")
            return
        except:
            pass

    # Print first bytes
    print(f"  first 32 bytes: {body[:32].hex()}")
    first_u32 = struct.unpack_from('<I', body, 0)[0]
    print(f"  first u32 LE: {first_u32:#010x} ({first_u32})")

    # LZSS variant scan: try different ref encoding schemes
    WINDOW_SIZE = 4096
    WINDOW_MASK = 0xFFF

    best_result = None
    best_params = None

    for init_pos in [0xFEE, 0x000]:
        for min_match in [2, 3]:
            for max_extra in [0x0F, 0x1F]:
                window = bytearray(WINDOW_SIZE)
                win_pos = init_pos
                output = bytearray()
                pos = 0
                error = False
                while pos < len(body) and len(output) < expected + 4096:
                    if pos >= len(body):
                        break
                    flags = body[pos]
                    pos += 1
                    for bit in range(8):
                        if pos >= len(body) or len(output) >= expected + 4096:
                            break
                        if flags & (1 << bit):
                            byte = body[pos]
                            pos += 1
                            output.append(byte)
                            window[win_pos] = byte
                            win_pos = (win_pos + 1) & WINDOW_MASK
                        else:
                            if pos + 1 >= len(body):
                                break
                            b0 = body[pos]
                            b1 = body[pos + 1]
                            pos += 2
                            if max_extra == 0x1F:
                                # 13-bit offset, 5-bit length
                                offset = b0 | ((b1 & 0xE0) << 3)
                                length = (b1 & 0x1F) + min_match
                            else:
                                # 12-bit offset, 4-bit length
                                offset = b0 | ((b1 & 0xF0) << 4)
                                length = (b1 & 0x0F) + min_match

                            for j in range(length):
                                byte = window[(offset + j) & WINDOW_MASK]
                                output.append(byte)
                                window[win_pos] = byte
                                win_pos = (win_pos + 1) & WINDOW_MASK

                size = len(output)
                if best_result is None or abs(size - expected) < abs(best_result - expected):
                    best_result = size
                    best_params = (init_pos, min_match, max_extra)

    params = best_params
    print(f"  Best LZSS: size={best_result} (init={params[0]:#05x}, min_match={params[1]}, max_extra={params[2]:#04x})")
    print(f"  Diff from expected: {best_result - expected}")

    # Also try with MSB-first flag bits
    for init_pos in [0xFEE]:
        window = bytearray(WINDOW_SIZE)
        win_pos = init_pos
        output = bytearray()
        pos = 0
        while pos < len(body) and len(output) < expected + 4096:
            flags = body[pos]
            pos += 1
            for bit in range(8):
                if pos >= len(body) or len(output) >= expected + 4096:
                    break
                if flags & (0x80 >> bit):
                    byte = body[pos]
                    pos += 1
                    output.append(byte)
                    window[win_pos] = byte
                    win_pos = (win_pos + 1) & WINDOW_MASK
                else:
                    if pos + 1 >= len(body):
                        break
                    b0 = body[pos]
                    b1 = body[pos + 1]
                    pos += 2
                    offset = b0 | ((b1 & 0xF0) << 4)
                    length = (b1 & 0x0F) + 3
                    for j in range(length):
                        byte = window[(offset + j) & WINDOW_MASK]
                        output.append(byte)
                        window[win_pos] = byte
                        win_pos = (win_pos + 1) & WINDOW_MASK
        print(f"  MSB-first LZSS: size={len(output)}")

    # Try: maybe it IS just VQ (small VQ or non-standard VQ)
    # For standard VQ, codebook = 2048 bytes then indices
    # Let's render VQ and save to see if it's recognizable
    if len(body) > 2048:
        from PIL import Image

        codebook = []
        for i in range(256):
            entry = []
            for j in range(4):
                off = i * 8 + j * 2
                if off + 2 <= 2048:
                    val = struct.unpack_from('<H', body, off)[0]
                    # ARGB4444
                    a = ((val >> 12) & 0xF) * 17
                    r = ((val >> 8) & 0xF) * 17
                    g = ((val >> 4) & 0xF) * 17
                    b = (val & 0xF) * 17
                    entry.append((r, g, b, a))
                else:
                    entry.append((0, 0, 0, 0))
            codebook.append(entry)

        indices = body[2048:]
        # Try rendering at header dimensions
        bw, bh = w // 2, h // 2
        n_idx = min(len(indices), bw * bh)
        img = Image.new('RGBA', (w, min(h, (n_idx // bw + 1) * 2)))
        pix = img.load()
        for i in range(n_idx):
            bx = i % bw
            by = i // bw
            entry = codebook[indices[i]]
            px, py = bx * 2, by * 2
            if px + 1 < img.width and py + 1 < img.height:
                pix[px, py] = entry[0]
                pix[px, py + 1] = entry[1]
                pix[px + 1, py] = entry[2]
                pix[px + 1, py + 1] = entry[3]

        out = f"work_kofnw/test_title_01/{os.path.splitext(name)[0]}_vq_argb4444.png"
        os.makedirs(os.path.dirname(out), exist_ok=True)
        img.save(out)
        print(f"  Saved VQ ARGB4444 render: {out}")

        # Also try RGB565
        codebook565 = []
        for i in range(256):
            entry = []
            for j in range(4):
                off = i * 8 + j * 2
                if off + 2 <= 2048:
                    val = struct.unpack_from('<H', body, off)[0]
                    r = ((val >> 11) & 0x1F) * 255 // 31
                    g = ((val >> 5) & 0x3F) * 255 // 63
                    b = (val & 0x1F) * 255 // 31
                    entry.append((r, g, b, 255))
                else:
                    entry.append((0, 0, 0, 255))
            codebook565.append(entry)

        img2 = Image.new('RGBA', (w, min(h, (n_idx // bw + 1) * 2)))
        pix2 = img2.load()
        for i in range(n_idx):
            bx = i % bw
            by = i // bw
            entry = codebook565[indices[i]]
            px, py = bx * 2, by * 2
            if px + 1 < img2.width and py + 1 < img2.height:
                pix2[px, py] = entry[0]
                pix2[px, py + 1] = entry[1]
                pix2[px + 1, py] = entry[2]
                pix2[px + 1, py + 1] = entry[3]

        out2 = f"work_kofnw/test_title_01/{os.path.splitext(name)[0]}_vq_rgb565.png"
        img2.save(out2)
        print(f"  Saved VQ RGB565 render: {out2}")

    print()


# Test all pvrt_direct GRC files
for f in ['0190_title_01.grc', '0191_title_mozi.grc', '0054_now00.grc']:
    path = f'work_kofnw/fs_extracted/{f}'
    if os.path.exists(path):
        test_file(path)
