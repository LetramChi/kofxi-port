#!/usr/bin/env python3
"""
Find GS P2 page header and the descriptor table at 0x04C158.
Parse the descriptor table that links page headers to their value tables.
"""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def sh4_to_file(addr):
    return addr - BASE

def file_to_sh4(off):
    return off + BASE

def read_string(off, max_len=48):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

def read_u32(off):
    return struct.unpack_from('<I', exe, off)[0]


# Parse the area around 0x0FF580 - 0x0FF700 to find GS P2 page header
print("=== Area 0x0FF540 - 0x0FF700 (before GS value tables, contains P2 page header?) ===\n")

off = 0x0FF540
end_off = 0x0FF700

while off < end_off:
    u32 = read_u32(off)
    
    # RGBA record (12 bytes)?
    if (u32 >> 24) == 0xFF:
        row = struct.unpack_from('<H', exe, off + 4)[0]
        col = struct.unpack_from('<H', exe, off + 6)[0]
        ptr = read_u32(off + 8)
        r = u32 & 0xFF; g = (u32 >> 8) & 0xFF; b = (u32 >> 16) & 0xFF
        
        if (ptr >> 24) == 0x8C:
            str_off = sh4_to_file(ptr)
            if 0 <= str_off < len(exe) and exe[str_off] >= 0x20:
                s = read_string(str_off, 32)
                print(f"  0x{off:06X}: [RGBA] ({r},{g},{b}) r={row:2d} c={col:2d}  → [{s}]")
                off += 12
                continue
        print(f"  0x{off:06X}: [RGBA] ({r},{g},{b}) r={row:2d} c={col:2d}  ptr=0x{ptr:08X}")
        off += 12
        continue
    
    # Small count?
    if u32 <= 0x20 and u32 > 0:
        next_u32 = read_u32(off + 4) if off + 4 < end_off else 0
        if (next_u32 >> 24) == 0xFF:
            print(f"  0x{off:06X}: [COUNT] = {u32}")
            off += 4
            continue
        
        next8 = read_u32(off + 8) if off + 8 < end_off else 0
        if (next8 >> 24) == 0xFF:
            pad = next_u32
            row = struct.unpack_from('<H', exe, off + 12)[0]
            col = struct.unpack_from('<H', exe, off + 14)[0]
            ptr = read_u32(off + 16)
            r = next8 & 0xFF; g = (next8 >> 8) & 0xFF; b = (next8 >> 16) & 0xFF
            if (ptr >> 24) == 0x8C:
                str_off = sh4_to_file(ptr)
                if 0 <= str_off < len(exe) and exe[str_off] >= 0x20:
                    s = read_string(str_off, 32)
                    kind = "TITLE" if pad == 0x10 else "VALUES"
                    print(f"\n  0x{off:06X}: [{kind:6s} HEADER] items={u32} pad=0x{pad:X}"
                          f"  ({r},{g},{b}) r={row:2d} c={col:2d}  [{s}]")
                    off += 20
                    continue
        
        print(f"  0x{off:06X}: [U32] = {u32}  (0x{u32:08X})")
        off += 4
        continue
    
    # Anything else
    print(f"  0x{off:06X}: [???] 0x{u32:08X}")
    off += 4


# Now parse the descriptor table at 0x04C158
# We see at 0x04C158: C0 F6 10 8C A4 B5 05 8C 48 B7 05 8C 5C B5 0F 8C
# Which is: ptr_to_P1_page, ptr, ptr, ptr
# Let's look at the broader context
print(f"\n\n=== Descriptor table around 0x04BD00 - 0x04C400 ===")
print(f"=== (looking for SH4 pointer sequences) ===\n")

# Show all SH4 pointers in this range
for off in range(0x04BD00, 0x04C400, 4):
    v = read_u32(off)
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 < fo < len(exe):
            # Is it a string?
            if exe[fo] >= 0x20 and exe[fo] < 0x7F:
                s = read_string(fo, 32)
                print(f"  0x{off:06X}: 0x{v:08X} → 0x{fo:06X}  [{s}]")
            else:
                # Read value at target
                tv = read_u32(fo)
                print(f"  0x{off:06X}: 0x{v:08X} → 0x{fo:06X}  (data: 0x{tv:08X})")
        else:
            print(f"  0x{off:06X}: 0x{v:08X} → OOB")

# Now let's look at the VERSUS LIMIT value area more carefully
# 0x0FF700 has count=8, but "VERSUS LIMIT values" has NO REFS
# The values: WITHOUT, BEAT BY 10, BEAT BY 20, BEAT BY 30
# But count=8? Let's see what's actually at that area

print("\n\n=== Re-parse 0x0FF700 area with correct value-list parsing ===\n")
# The structure for a value list is:
#   u32 count
#   u32 pad = 8  (record size?)
#   count × { u32 rgba, u16 row, u16 col, u32 str_ptr } = 12 bytes each
# Wait, let me re-examine. The "COUNT=8" might actually be count=8 for the RGBA 
# at 0xFF704, and 0xFF710's [8,8] might be [count=8, pad=8].
# Let me look at what's BEFORE 0x0FF700

print("=== Hex dump 0x0FF6E0 - 0x0FF760 ===")
for off in range(0x0FF6E0, 0x0FF760, 4):
    v = read_u32(off)
    hex4 = ' '.join(f'{b:02X}' for b in exe[off:off+4])
    annotation = ""
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 <= fo < len(exe) and exe[fo] >= 0x20:
            annotation = f"  → [{read_string(fo, 20)}]"
    elif (v >> 24) == 0xFF:
        r = v & 0xFF; g = (v >> 8) & 0xFF; b2 = (v >> 16) & 0xFF
        annotation = f"  RGBA({r},{g},{b2})"
    elif v <= 0x20:
        annotation = f"  count_or_pad={v}"
    print(f"  0x{off:06X}: {hex4}  (0x{v:08X}){annotation}")
