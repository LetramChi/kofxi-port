#!/usr/bin/env python3
"""Quick analysis of UNI file structure."""
import struct, sys

path = sys.argv[1] if len(sys.argv) > 1 else "fs_extracted/0004_0000.UNI"
with open(path, "rb") as f:
    data = f.read()

print("UNI size: %d bytes (%.2f MB)" % (len(data), len(data)/1024/1024))

num_entries = struct.unpack_from("<I", data, 0)[0]
config_offset = struct.unpack_from("<I", data, 4)[0]
print("Section table entries: %d" % num_entries)
print("Config data offset: 0x%X" % config_offset)

print("\nSection Table:")
sections = {}
off = 8
while off < config_offset:
    raw = struct.unpack_from("<I", data, off)[0]
    if raw == 0xFFFFFFFF:
        print("  Offset 0x%04X: TERMINATOR" % off)
        break
    section_id = (raw >> 24) & 0xFF
    section_offset = raw & 0x00FFFFFF
    sections[section_id] = section_offset
    print("  Offset 0x%04X: Section %2d -> data offset 0x%06X" % (off, section_id, section_offset))
    off += 4

sorted_secs = sorted(sections.items(), key=lambda x: x[1])
print("\nSection sizes:")
for i, (sid, soff) in enumerate(sorted_secs):
    if i + 1 < len(sorted_secs):
        next_off = sorted_secs[i+1][1]
    else:
        next_off = len(data)
    size = next_off - soff
    print("  Section %2d: offset 0x%06X, size %d bytes (%.1f KB)" % (sid, soff, size, size/1024))

# Check SOSB magic in sections 13 and 15
for sid in [13, 15]:
    if sid in sections:
        soff = sections[sid]
        magic = data[soff:soff+4]
        print("\nSection %d magic: %s (hex: %s)" % (sid, magic, magic.hex()))
        if magic == b"SOSB":
            version = struct.unpack_from("<I", data, soff+4)[0]
            payload_size = struct.unpack_from("<I", data, soff+8)[0]
            entry_count = struct.unpack_from("<I", data, soff+12)[0]
            print("  Version: %d, Payload: %d, Entries: %d" % (version, payload_size, entry_count))

# Section 10 - animation frame table
if 10 in sections:
    s10_off = sections[10]
    s10_end = len(data)
    for sid2, soff2 in sorted_secs:
        if soff2 > s10_off:
            s10_end = soff2
            break
    s10_size = s10_end - s10_off
    num_frames = s10_size // 4
    print("\nSection 10: %d u32 entries (frame offsets)" % num_frames)
    # Show first 10
    for i in range(min(10, num_frames)):
        val = struct.unpack_from("<I", data, s10_off + i*4)[0]
        print("  Frame %d: offset 0x%06X" % (i, val))

# Section 11 - sprite tile descriptors
if 11 in sections:
    s11_off = sections[11]
    count = struct.unpack_from("<I", data, s11_off)[0]
    print("\nSection 11: tile count = %d" % count)
