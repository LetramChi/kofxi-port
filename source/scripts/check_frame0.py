#!/usr/bin/env python3
"""Check frame 0 anomaly and state_type issue."""
import sys, struct
sys.path.insert(0, 'src')

uni_path = 'fs_extracted/0066_001F.UNI'
with open(uni_path, 'rb') as f:
    uni_data = f.read()

# Manually parse Section 10
from pal_uni_parser import UNIFile
uni = UNIFile.parse(uni_data)
s10 = uni.sections[10]
data = s10.data

# First u32
first = struct.unpack_from('<I', data, 0)[0]
table_count = first // 4
print(f"Table entries: {table_count}")

# Check what's at offset 0x400 (frame 0)
off0 = struct.unpack_from('<I', data, 0)[0]
print(f"\nFrame 0 at offset 0x{off0:X}")
raw = data[off0:off0+64]
print(f"First 64 bytes at frame 0: {raw.hex(' ').upper()}")
print(f"  byte 0 (dur): {raw[0]}")
print(f"  byte 1 (flags): 0x{raw[1]:02X}")
print(f"  byte 2 (st): {raw[2]}")
print(f"  byte 7 (hb_flags): 0x{raw[7]:02X}")

# Wait - first entry of offset table is at index 0, value = 0x400
# But 0x400 is also the FIRST VALUE (table size indicator)
# So offset[0] points to... itself? That's wrong.

# Let's read offset table properly
print(f"\nOffset table entries:")
for i in range(min(10, table_count)):
    off = struct.unpack_from('<I', data, i * 4)[0]
    print(f"  [{i}] 0x{off:05X}")

# The FIRST value (0x400) is the offset to the FIRST frame
# So the offset table starts at byte 0x400, not at byte 0
# Let's re-read: bytes 0-3 = 0x400 means "offset table is at 0x400"
# Or: bytes 0-3 = size of something

# Actually, from the code: first_off // 4 = table_count
# first_off = 0x400 = 1024
# table_count = 256
# So there are 256 u32 offsets starting at byte 4

print(f"\nReal offset table (starting at byte 4):")
for i in range(10):
    off = struct.unpack_from('<I', data, 4 + i * 4)[0]
    # Read header at that offset
    if off < len(data) and off > 0x400:
        hdr = data[off:off+32]
        print(f"  [{i}] 0x{off:05X} dur={hdr[0]} flags=0x{hdr[1]:02X} st={hdr[2]}")
