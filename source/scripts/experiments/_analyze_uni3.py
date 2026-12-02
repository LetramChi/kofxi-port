#!/usr/bin/env python3
"""Deep analysis of tile descriptors and frame data."""
import struct

with open("fs_extracted/0004_0000.UNI", "rb") as f:
    data = f.read()

# Parse sections
sections = {}
off = 8
while True:
    raw = struct.unpack_from("<I", data, off)[0]
    if raw == 0xFFFFFFFF:
        break
    sections[(raw >> 24) & 0xFF] = raw & 0x00FFFFFF
    off += 4

sorted_secs = sorted(sections.items(), key=lambda x: x[1])
section_sizes = {}
for i, (sid, soff) in enumerate(sorted_secs):
    next_off = sorted_secs[i+1][1] if i+1 < len(sorted_secs) else len(data)
    section_sizes[sid] = next_off - soff

# Section 11 tile descriptors
s11_off = sections[11]
tile_count = struct.unpack_from("<I", data, s11_off)[0]
offsets = []
for i in range(tile_count):
    offsets.append(struct.unpack_from("<I", data, s11_off + 4 + i*4)[0])

print("=== Tile Descriptor Data (first 10 tiles) ===")
for i in range(10):
    addr = s11_off + offsets[i]
    size = (offsets[i+1] - offsets[i]) if i+1 < len(offsets) else 64
    print("Tile %d: sec11+0x%04X (abs 0x%06X), size=%d bytes" % (i, offsets[i], addr, size))
    row = data[addr:addr+min(size, 64)]
    for j in range(0, len(row), 16):
        chunk = row[j:j+16]
        hex_str = " ".join("%02X" % b for b in chunk)
        print("  %s" % hex_str)
    # Try interpreting as structured data
    # Hypothesis: each tile descriptor has sub-tile entries
    # Let's read as i16 pairs
    print("  As i16s:", [struct.unpack_from("<h", data, addr+j)[0] for j in range(0, min(size, 32), 2)])

# Section 10 frame offsets
print("\n=== Section 10 Frame Data ===")
s10_off = sections[10]
s10_size = section_sizes[10]
num_frame_offsets = s10_size // 4
print("Total frame offset entries: %d" % num_frame_offsets)
# Frame offsets - check what they point to relative to section 1 start
s1_off = sections[1]
for frame_idx in range(5):
    frame_off = struct.unpack_from("<I", data, s10_off + frame_idx*4)[0]
    # These could be absolute, relative to file start, or relative to some section
    print("Frame %d: offset=0x%06X" % (frame_idx, frame_off))
    # Try as absolute file offset
    if frame_off < len(data):
        print("  absolute: %s" % data[frame_off:frame_off+16].hex())

# Section 4 move definitions
print("\n=== Section 4: First 128 bytes ===")
s4_off = sections[4]
for i in range(0, 128, 16):
    chunk = data[s4_off+i:s4_off+i+16]
    hex_str = " ".join("%02X" % b for b in chunk)
    print("  %04X: %s" % (i, hex_str))

# Check section 3 - animation sequence descriptors (links moves to frame sequences)
print("\n=== Section 3: Animation Sequence Descriptors (first 128 bytes) ===")
s3_off = sections[3]
for i in range(0, 128, 16):
    chunk = data[s3_off+i:s3_off+i+16]
    hex_str = " ".join("%02X" % b for b in chunk)
    print("  %04X: %s" % (i, hex_str))
