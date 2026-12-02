#!/usr/bin/env python3
"""Probe common LZSS layout variants without claiming a decoder result.

This is an experiment helper.  It reports output length and known magic only;
it does not overwrite extracted resources.
"""
from pathlib import Path
import argparse
import struct


def decode(data, start, literal_when_one, offset_mode, length_bias, init):
    declared = struct.unpack_from("<I", data)[0]
    target = declared if start == 4 else max(0, declared - start)
    window = bytearray(4096)
    win_pos = init & 0xFFF
    out = bytearray()
    pos = start
    while pos < len(data) and len(out) < target:
        flags = data[pos]
        pos += 1
        for bit in range(8):
            if pos >= len(data) or len(out) >= target:
                break
            literal = bool(flags & (1 << bit)) == literal_when_one
            if literal:
                value = data[pos]
                pos += 1
                out.append(value)
                window[win_pos] = value
                win_pos = (win_pos + 1) & 0xFFF
                continue
            if pos + 1 >= len(data):
                return bytes(out)
            b0, b1 = data[pos], data[pos + 1]
            pos += 2
            if offset_mode == "low-high":
                offset = b0 | ((b1 & 0xF0) << 4)
            else:
                offset = (b0 << 4) | (b1 >> 4)
            length = (b1 & 0x0F) + length_bias
            for i in range(length):
                if len(out) >= target:
                    break
                value = window[(offset + i) & 0xFFF]
                out.append(value)
                window[win_pos] = value
                win_pos = (win_pos + 1) & 0xFFF
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+", type=Path)
    args = ap.parse_args()
    variants = []
    for start in (4, 0x20):
        for literal_when_one in (False, True):
            for offset_mode in ("low-high", "high-low"):
                for bias in (2, 3, 4):
                    for init in (0, 0xFEE, 0xFFF):
                        variants.append((start, literal_when_one, offset_mode, bias, init))
    for path in args.files:
        data = path.read_bytes()
        declared = struct.unpack_from("<I", data)[0]
        print(f"\n{path.name}: file={len(data)} declared=0x{declared:x}")
        rows = []
        for variant in variants:
            out = decode(data, *variant)
            score = sum(out.startswith(magic) for magic in (b"maz", b"GBIX", b"PVRT", b"PVPL"))
            if score or len(out) >= (declared if variant[0] == 4 else declared - variant[0]) * 0.95:
                rows.append((score, len(out), variant, out[:8].hex()))
        for score, length, variant, prefix in sorted(rows, reverse=True)[:12]:
            print(f"  score={score} out={length} start=0x{variant[0]:x} "
                  f"lit1={variant[1]} off={variant[2]} bias={variant[3]} "
                  f"init=0x{variant[4]:03x} prefix={prefix}")


if __name__ == "__main__":
    main()
