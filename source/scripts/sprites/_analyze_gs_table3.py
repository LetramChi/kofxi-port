#!/usr/bin/env python3
"""
Game settings menu table parser - variable-length structure.

Each menu ITEM has:
  - For value arrays: u32 count, then count × 12-byte records
    Each value record: { u32 rgba, u16 row, u16 col, u32 str_ptr }
  
  - For menu pages: header + items

Let me start from raw hex and manually identify boundaries.
"""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def sh4_to_file(addr):
    return addr - BASE

def read_string(off, max_len=48):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

def read_u32(off):
    return struct.unpack_from('<I', exe, off)[0]

def read_u16(off):
    return struct.unpack_from('<H', exe, off)[0]

def try_parse_ptr(off):
    """Try to parse a SH4 pointer and return the string it points to."""
    v = read_u32(off)
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 <= fo < len(exe) and exe[fo] >= 0x20:
            return read_string(fo)
    return None

# Let me look at known menu definitions in exe_editor.py first
# The exe_editor has dicts like game_settings_p1, etc.
# Those presumably come from this area

# Let me just do a thorough hex dump with annotations
# Focus on the actual structure by looking at pointer/RGBA patterns

print("=== Hex dump with annotations: 0x0FF700 - 0x0FFD60 ===\n")

off = 0x0FF700
end = 0x0FFD60

while off < end:
    u32 = read_u32(off)
    
    # Is this RGBA (alpha=0xFF)?
    if (u32 >> 24) == 0xFF:
        row = read_u16(off + 4)
        col = read_u16(off + 6)
        ptr = read_u32(off + 8)
        r = u32 & 0xFF; g = (u32 >> 8) & 0xFF; b = (u32 >> 16) & 0xFF
        
        s = try_parse_ptr(off + 8)
        if s:
            print(f"  0x{off:06X}: [RGBA] ({r},{g},{b}) r={row:2d} c={col:2d}  → [{s}]")
        else:
            print(f"  0x{off:06X}: [RGBA] ({r},{g},{b}) r={row:2d} c={col:2d}  ptr=0x{ptr:08X}")
        off += 12  # RGBA records are 12 bytes
        continue
    
    # Is this a small count?
    if u32 <= 0x20 and u32 > 0:
        # Peek ahead to see if next u32 is RGBA
        next_u32 = read_u32(off + 4) if off + 4 < end else 0
        if (next_u32 >> 24) == 0xFF:
            print(f"  0x{off:06X}: [COUNT] = {u32}")
            off += 4
            continue
        
        # Or is next+8 a RGBA? (header structure: count, pad, RGBA, ...)
        next8 = read_u32(off + 8) if off + 8 < end else 0
        if (next8 >> 24) == 0xFF:
            pad = next_u32
            row = read_u16(off + 12)
            col = read_u16(off + 14)
            s = try_parse_ptr(off + 16)
            r = next8 & 0xFF; g = (next8 >> 8) & 0xFF; b = (next8 >> 16) & 0xFF
            
            if s:
                print(f"\n  0x{off:06X}: [PAGE HEADER] items={u32} pad=0x{pad:X}"
                      f"  ({r},{g},{b}) r={row:2d} c={col:2d}  [{s}]")
            else:
                print(f"\n  0x{off:06X}: [PAGE HEADER] items={u32} pad=0x{pad:X}"
                      f"  ({r},{g},{b}) r={row:2d} c={col:2d}")
            off += 20
            continue
        
        # Just a plain u32
        print(f"  0x{off:06X}: [U32] = {u32}  (0x{u32:08X})")
        off += 4
        continue
    
    # Something else
    hex4 = ' '.join(f'{x:02X}' for x in exe[off:off+4])
    print(f"  0x{off:06X}: [???] {hex4}  (0x{u32:08X})")
    off += 4
