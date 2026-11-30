#!/usr/bin/env python3
"""Analyze game_settings item table structure (config records at 0x0FF700-0x0FFD60)."""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def sh4_to_file(addr):
    return addr - BASE

def read_string(off, max_len=32):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

# Each config record is 16 bytes (based on color scan pattern):
# +0x00: u32 RGBA color (alpha=0xFF for valid entries)
# +0x04: u16 row
# +0x06: u16 col
# +0x08: u32 SH4 pointer to string
# +0x0C: u32 ??? (could be count, link, size, etc.)

print("=== Game Settings Config Records (0x0FF700-0x0FFD60) ===")
print("=== Format: RGBA | row,col | SH4_ptr → string | field3 ===\n")

# Scan in 16-byte records looking for valid entries
for off in range(0x0FF700, 0x0FFD60, 16):
    rgba = struct.unpack_from('<I', exe, off)[0]
    row = struct.unpack_from('<H', exe, off + 4)[0]
    col = struct.unpack_from('<H', exe, off + 6)[0]
    ptr = struct.unpack_from('<I', exe, off + 8)[0]
    field3 = struct.unpack_from('<I', exe, off + 12)[0]
    
    alpha = (rgba >> 24) & 0xFF
    r = rgba & 0xFF
    g = (rgba >> 8) & 0xFF
    b = (rgba >> 16) & 0xFF
    
    # Show all records, mark valid ones
    hex_bytes = ' '.join(f'{x:02X}' for x in exe[off:off+16])
    
    if alpha == 0xFF and (ptr >> 24) == 0x8C:
        str_off = sh4_to_file(ptr)
        if 0 <= str_off < len(exe):
            s = read_string(str_off)
            print(f"  0x{off:06X}: RGBA({r:3d},{g:3d},{b:3d},{alpha:3d})"
                  f"  row={row:2d} col={col:2d}"
                  f"  ptr=0x{ptr:08X}→0x{str_off:06X}"
                  f"  field3=0x{field3:08X}"
                  f"  [{s!r}]")
        else:
            print(f"  0x{off:06X}: RGBA({r:3d},{g:3d},{b:3d},{alpha:3d})"
                  f"  row={row:2d} col={col:2d}"
                  f"  ptr=0x{ptr:08X} (OOB)"
                  f"  field3=0x{field3:08X}")
    elif rgba == 0 and ptr == 0 and field3 == 0:
        pass  # skip empty records
    else:
        # Non-standard record, still show it
        print(f"  0x{off:06X}: {hex_bytes}  (non-standard)")

# Now specifically look at the menu counter/link area
# The CONFIGURATION menu counter is at 0x104CA8 (patched to 7)
print(f"\n=== Menu counters / link data ===")
for name, counter_off in [
    ("CONFIGURATION", 0x104CA8),
    ("GAME SETTINGS P1 area", 0x0FFD40),
    ("GAME SETTINGS P1 area", 0x0FFD50),
]:
    val = struct.unpack_from('<I', exe, counter_off)[0]
    hex_ctx = ' '.join(f'{x:02X}' for x in exe[counter_off:counter_off+16])
    print(f"  {name:24s} 0x{counter_off:06X}: {hex_ctx}  (u32={val})")

# Look for menu separators/headers between the item regions
print(f"\n=== Full dump 0x0FFD30-0x0FFE00 (around game settings P1 strings) ===")
for off in range(0x0FFD30, 0x0FFE00, 16):
    chunk = exe[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f"  0x{off:06X}: {hex_s}  {asc}")

# Look at the Time Release rendering records
print(f"\n=== Time Release rendering records (0x0FFB40-0x0FFBF0) ===")
for off in range(0x0FFB40, 0x0FFBF0, 16):
    rgba = struct.unpack_from('<I', exe, off)[0]
    row = struct.unpack_from('<H', exe, off + 4)[0]
    col = struct.unpack_from('<H', exe, off + 6)[0]
    ptr = struct.unpack_from('<I', exe, off + 8)[0]
    field3 = struct.unpack_from('<I', exe, off + 12)[0]
    
    alpha = (rgba >> 24) & 0xFF
    r = rgba & 0xFF
    g = (rgba >> 8) & 0xFF
    b = (rgba >> 16) & 0xFF
    
    if alpha == 0xFF and (ptr >> 24) == 0x8C:
        str_off = sh4_to_file(ptr)
        if 0 <= str_off < len(exe):
            s = read_string(str_off)
            print(f"  0x{off:06X}: RGBA({r:3d},{g:3d},{b:3d})"
                  f"  row={row:2d} col={col:2d}"
                  f"  →0x{str_off:06X} [{s!r}]"
                  f"  f3=0x{field3:08X}")
    else:
        hex_bytes = ' '.join(f'{x:02X}' for x in exe[off:off+16])
        if any(exe[off+i] != 0 for i in range(16)):
            print(f"  0x{off:06X}: {hex_bytes}")

# Dump the area around GAME SETTINGS P2 (0x0FFE50-0x0FFF00)
print(f"\n=== Game Settings P2 records area (0x0FFE50-0x0FFF00) ===")
for off in range(0x0FFE50, 0x0FFF00, 16):
    rgba = struct.unpack_from('<I', exe, off)[0]
    row = struct.unpack_from('<H', exe, off + 4)[0]
    col = struct.unpack_from('<H', exe, off + 6)[0]
    ptr = struct.unpack_from('<I', exe, off + 8)[0]
    field3 = struct.unpack_from('<I', exe, off + 12)[0]
    
    alpha = (rgba >> 24) & 0xFF
    r = rgba & 0xFF
    g = (rgba >> 8) & 0xFF
    b = (rgba >> 16) & 0xFF
    
    hex_bytes = ' '.join(f'{x:02X}' for x in exe[off:off+16])
    
    if alpha == 0xFF and (ptr >> 24) == 0x8C:
        str_off = sh4_to_file(ptr)
        if 0 <= str_off < len(exe):
            s = read_string(str_off)
            print(f"  0x{off:06X}: RGBA({r:3d},{g:3d},{b:3d})"
                  f"  row={row:2d} col={col:2d}"
                  f"  →0x{str_off:06X} [{s!r}]"
                  f"  f3=0x{field3:08X}")
        else:
            print(f"  0x{off:06X}: {hex_bytes}  (RGBA valid, ptr OOB)")
    elif any(exe[off+i] != 0 for i in range(16)):
        print(f"  0x{off:06X}: {hex_bytes}")

# Also look at how game_settings P1 items link to P2
# and how the counter/link field3 works
print(f"\n=== All valid config records with decoded field3 ===")
print(f"=== (0x0FF800-0x100050, sorted by record) ===\n")

valid_records = []
for off in range(0x0FF800, 0x100050, 16):
    rgba = struct.unpack_from('<I', exe, off)[0]
    alpha = (rgba >> 24) & 0xFF
    ptr = struct.unpack_from('<I', exe, off + 8)[0]
    
    if alpha == 0xFF and (ptr >> 24) == 0x8C:
        row = struct.unpack_from('<H', exe, off + 4)[0]
        col = struct.unpack_from('<H', exe, off + 6)[0]
        field3 = struct.unpack_from('<I', exe, off + 12)[0]
        str_off = sh4_to_file(ptr)
        r = rgba & 0xFF
        g = (rgba >> 8) & 0xFF
        b = (rgba >> 16) & 0xFF
        if 0 <= str_off < len(exe):
            s = read_string(str_off, 24)
            valid_records.append((off, r, g, b, row, col, str_off, s, field3))

# Group by consecutive row values to identify menus
prev_row = -1
for off, r, g, b, row, col, str_off, s, field3 in valid_records:
    if row < prev_row - 1:
        print()  # visual separator between menus
    
    # Try to decode field3
    f3_desc = ""
    if (field3 >> 24) == 0x8C:
        target = sh4_to_file(field3)
        if 0 <= target < len(exe):
            f3_str = read_string(target, 16)
            f3_desc = f"→{f3_str!r}"
    elif field3 < 0x100:
        f3_desc = f"count={field3}"
    elif field3 == 0:
        f3_desc = "0"
    
    print(f"  0x{off:06X}: ({r:3d},{g:3d},{b:3d}) r={row:2d} c={col:2d}"
          f"  [{s:24s}]  f3=0x{field3:08X} {f3_desc}")
    prev_row = row
