#!/usr/bin/env python3
"""Debug script to investigate ADX extraction issues."""
import struct
import os
import zlib

BASE = "/Users/paulosandoval/Documents/Coding/kofxi_aw_modding"
DEC_DIR = os.path.join(BASE, "decrypted")

# Check if mrom4 at offset 0x11000 looks like an ADX header
# ADX files start with 0x80 0x00
print("=" * 60)
print("TEST 1: Check mrom4.dec at offset 0x11000 for ADX header")
print("=" * 60)
with open(os.path.join(DEC_DIR, 'ax3204m01.mrom4.dec'), 'rb') as f:
    f.seek(0x11000)
    data = f.read(32)
    print(f'mrom4 @ 0x11000: {data[:16].hex(" ")}')
    if data[0] == 0x80 and data[1] == 0x00:
        print('=> Looks like ADX header!')
        copyright_offset = struct.unpack('>H', data[2:4])[0]
        print(f'   Copyright offset: {copyright_offset}')
    else:
        print('=> NOT an ADX header')

print()
print("=" * 60)
print("TEST 2: ROM file sizes")
print("=" * 60)
mroms = [
    "ax3201m01.mrom1.dec",
    "ax3202m01.mrom2.dec",
    "ax3203m01.mrom3.dec",
    "ax3204m01.mrom4.dec",
    "ax3205m01.mrom5.dec",
    "ax3206m01.mrom6.dec",
    "ax3207m01.mrom7.dec",
]
for name in mroms:
    path = os.path.join(DEC_DIR, name)
    size = os.path.getsize(path)
    print(f"  {name}: {size:,} bytes ({size // (1024*1024)} MB)")

print()
print("=" * 60)
print("TEST 3: Verify CRC32 of original encrypted ROMs")
print("=" * 60)
rom_specs = [
    ("ax3201p01.fmem1", 0x6dbdd71b),
    ("ax3201m01.mrom1", 0x7f9d6af9),
    ("ax3202m01.mrom2", 0x1ae40afa),
    ("ax3203m01.mrom3", 0x8c5e3bfd),
    ("ax3204m01.mrom4", 0xba97f80c),
    ("ax3205m01.mrom5", 0x3c747067),
    ("ax3206m01.mrom6", 0xcb81e5f5),
    ("ax3207m01.mrom7", 0x164f6329),
]
for name, expected_crc in rom_specs:
    path = os.path.join(BASE, name)
    if os.path.exists(path):
        with open(path, 'rb') as f:
            data = f.read()
        actual_crc = zlib.crc32(data) & 0xFFFFFFFF
        status = "OK" if actual_crc == expected_crc else "MISMATCH"
        print(f"  {name}: CRC32=0x{actual_crc:08x} (expected 0x{expected_crc:08x}) [{status}]")
    else:
        print(f"  {name}: NOT FOUND")

print()
print("=" * 60)
print("TEST 4: Build sequential (no-gap) buffer and check ADX00B2")
print("=" * 60)
# Build buffer with sequential MROMs (no gaps)
seq_buffer = bytearray()
for name in mroms:
    path = os.path.join(DEC_DIR, name)
    with open(path, 'rb') as f:
        seq_buffer.extend(f.read())
print(f"  Sequential buffer size: {len(seq_buffer):,} bytes ({len(seq_buffer)//(1024*1024)} MB)")

# Check ADX00B2 at offset 0x06011000 in sequential buffer
offset = 0x06011000
data_seq = seq_buffer[offset:offset+32]
print(f"  Sequential buffer @ 0x{offset:08X}: {data_seq[:16].hex(' ')}")
if data_seq[0] == 0x80 and data_seq[1] == 0x00:
    print("  => VALID ADX header in sequential buffer!")
else:
    print("  => NOT an ADX header in sequential buffer")

# Now check with gapped buffer (current code behavior)
print()
print("=" * 60)
print("TEST 5: Build gapped buffer (current code) and check ADX00B2")
print("=" * 60)

import g1rom_fs
gapped_buffer = g1rom_fs.build_mpr_data_from_decrypted(DEC_DIR, verbose=False)
print(f"  Gapped buffer size: {len(gapped_buffer):,} bytes ({len(gapped_buffer)//(1024*1024)} MB)")

data_gap = gapped_buffer[offset:offset+32]
print(f"  Gapped buffer @ 0x{offset:08X}: {data_gap[:16].hex(' ')}")
if data_gap[0] == 0x80 and data_gap[1] == 0x00:
    print("  => VALID ADX header in gapped buffer")
else:
    print("  => NOT an ADX header in gapped buffer (likely zeros from gap)")
    print(f"     All zeros? {all(b == 0 for b in data_gap)}")

print()
print("=" * 60)
print("TEST 6: Check how many files fall in gap regions")
print("=" * 60)
# Parse filesystem with gapped buffer 
fs = g1rom_fs.parse_filesystem(gapped_buffer, verbose=False)
gap_files = []
for entry in fs.entries:
    if entry.is_dir:
        continue
    # Check if entry falls in gap regions of gapped buffer
    # Gap 1: 0x06000000 - 0x07FFFFFF
    # Gap 2: 0x0E000000 - 0x0FFFFFFF
    if (0x06000000 <= entry.offset < 0x08000000) or (0x0E000000 <= entry.offset < 0x10000000):
        gap_files.append(entry)
    # Also check if file SPANS into a gap
    end = entry.offset + entry.size
    if entry.offset < 0x06000000 and end > 0x06000000:
        gap_files.append(entry)
    if entry.offset < 0x0E000000 and end > 0x0E000000:
        gap_files.append(entry)

print(f"  Files with offsets in gap regions: {len(gap_files)}")
for e in gap_files[:20]:
    print(f"    {e.index:4d} {e.name:<20s} offset=0x{e.offset:08X} size={e.size}")
if len(gap_files) > 20:
    print(f"    ... and {len(gap_files) - 20} more")

print()
print("=" * 60)
print("TEST 7: Check last file offset (should determine total data extent)")
print("=" * 60)
max_entry = max((e for e in fs.entries if not e.is_dir and e.size > 0), 
                key=lambda e: e.offset + e.size)
print(f"  Last file: {max_entry.name} at offset 0x{max_entry.offset:08X}")
print(f"  End: 0x{max_entry.offset + max_entry.size:08X}")
print(f"  Fits in 7 sequential MROMs (0x0E000000)? {max_entry.offset + max_entry.size <= 0x0E000000}")
