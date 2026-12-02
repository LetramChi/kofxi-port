#!/usr/bin/env python3
"""Inspect the possible raw PVR wrapper preceding a KOF XI LZ stream."""
from pathlib import Path
import struct
import sys


def decode_candidate(data: bytes) -> bytes:
    """Decode the candidate format: 32-byte wrapper + LZSS payload."""
    declared = struct.unpack_from("<I", data, 0)[0]
    target = max(0, declared - 32)
    window = bytearray(4096)
    win_pos = 0xFEE
    out = bytearray()
    pos = 0x20
    while pos < len(data) and len(out) < target:
        flags = data[pos]
        pos += 1
        for bit in range(8):
            if pos >= len(data) or len(out) >= target:
                break
            if flags & (1 << bit):
                value = data[pos]
                pos += 1
                out.append(value)
                window[win_pos] = value
                win_pos = (win_pos + 1) & 0xFFF
            else:
                if pos + 1 >= len(data):
                    break
                b0, b1 = data[pos], data[pos + 1]
                pos += 2
                offset = b0 | ((b1 & 0xF0) << 4)
                for i in range((b1 & 0x0F) + 3):
                    value = window[(offset + i) & 0xFFF]
                    out.append(value)
                    window[win_pos] = value
                    win_pos = (win_pos + 1) & 0xFFF
    return data[:0x20] + out


def main() -> None:
    p = Path(sys.argv[1])
    d = p.read_bytes()
    declared = struct.unpack_from("<I", d, 0)[0]
    print(f"file={p} bytes={len(d)} declared=0x{declared:x}")
    print("offset 0x04..0x24:", d[4:36].hex(" "))
    for sig in (b"GBIX", b"PVRT"):
        print(f"{sig.decode()} offset:", d.find(sig))
    print("candidate payload offset: 0x20")
    candidate = decode_candidate(d)
    output = p.with_suffix(p.suffix + ".wrapped.dec")
    output.write_bytes(candidate)
    print(f"candidate output: {output} bytes={len(candidate)}")


if __name__ == "__main__":
    main()
