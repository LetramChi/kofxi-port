#!/usr/bin/env python3
"""Deep dive into Section 11 tile descriptors and SOSP pages."""
import struct, sys

path = sys.argv[1] if len(sys.argv) > 1 else "fs_extracted/0004_0000.UNI"
with open(path, "rb") as f:
    data = f.read()

# Parse sections
sections = {}
off = 8
while True:
    raw = struct.unpack_from("<I", data, off)[0]
    if raw == 0xFFFFFFFF:
        break
    sid = (raw >> 24) & 0xFF
    soff = raw & 0x00FFFFFF
    sections[sid] = soff
    off += 4

sorted_secs = sorted(sections.items(), key=lambda x: x[1])
section_sizes = {}
for i, (sid, soff) in enumerate(sorted_secs):
    next_off = sorted_secs[i+1][1] if i+1 < len(sorted_secs) else len(data)
    section_sizes[sid] = next_off - soff

# --- Section 11: Sprite tile metadata ---
s11_off = sections[11]
s11_size = section_sizes[11]
tile_count = struct.unpack_from("<I", data, s11_off)[0]
print("=== Section 11: Sprite Tile Descriptors ===")
print("Tile count: %d" % tile_count)

# After count, there should be an offset table
# Let's see the structure
print("\nFirst 64 bytes after count:")
for i in range(64):
    b = data[s11_off + 4 + i]
    if i % 16 == 0:
        print("  %04X: " % (4 + i), end="")
    print("%02X " % b, end="")
    if i % 16 == 15:
        print()

# The offset table might be tile_count * u32
offset_table_size = tile_count * 4
print("\nOffset table would be %d bytes" % offset_table_size)
print("First 20 tile offsets:")
for i in range(min(20, tile_count)):
    val = struct.unpack_from("<I", data, s11_off + 4 + i*4)[0]
    print("  Tile %3d: offset 0x%06X" % (i, val))

# --- Section 13: SOSB container ---
print("\n=== Section 13: SOSB Container ===")
s13_off = sections[13]
magic = data[s13_off:s13_off+4]
version = struct.unpack_from("<I", data, s13_off+4)[0]
payload = struct.unpack_from("<I", data, s13_off+8)[0]
count = struct.unpack_from("<I", data, s13_off+12)[0]
print("Magic: %s, Version: %d, Payload: %d, Entries: %d" % (magic, version, payload, count))

print("SOSP offsets (relative to SOSB start):")
for i in range(count):
    sosp_off = struct.unpack_from("<I", data, s13_off+16+i*4)[0]
    abs_off = s13_off + sosp_off
    sosp_magic = data[abs_off:abs_off+4]
    sosp_idx = struct.unpack_from("<H", data, abs_off+4)[0]
    sosp_data_size = struct.unpack_from("<H", data, abs_off+6)[0]
    sosp_extra = struct.unpack_from("<I", data, abs_off+8)[0]
    print("  SOSP %2d: rel_off=0x%06X abs_off=0x%06X magic=%s idx=%d data_size=%d extra=0x%X" % (
        i, sosp_off, abs_off, sosp_magic, sosp_idx, sosp_data_size, sosp_extra))
    # Show first 32 bytes of SOSP header
    print("    Header: %s" % data[abs_off:abs_off+32].hex())

# --- Section 12: Sprite config header ---
print("\n=== Section 12: Sprite Config (32 bytes) ===")
s12_off = sections[12]
print("  %s" % data[s12_off:s12_off+32].hex())
vals = struct.unpack_from("<8I", data, s12_off)
print("  As u32s: %s" % str(vals))
vals16 = struct.unpack_from("<16H", data, s12_off)
print("  As u16s: %s" % str(vals16))

# --- Section 22: Raw pixel data ---
print("\n=== Section 22: Raw 4bpp Pixel Data ===")
s22_off = sections[22]
s22_size = section_sizes[22]
print("Offset: 0x%06X, Size: %d bytes" % (s22_off, s22_size))
print("First 64 bytes:")
for i in range(64):
    b = data[s22_off + i]
    if i % 16 == 0:
        print("  %04X: " % i, end="")
    print("%02X " % b, end="")
    if i % 16 == 15:
        print()
