#!/usr/bin/env python3
"""Analyze game_settings item table - correct 12-byte record alignment."""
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

# Looking at the pattern more carefully from the dump:
# At 0x0FF780:
#   C0 C0 C0 FF  18 00 16 00  30 FD 10 8C  08 00 00 00
#   C0 C0 C0 FF  18 00 16 00  34 FD 10 8C  02 00 00 00
#
# These are clearly value options (OFF/ON), each 12 bytes:
#   RGBA(4) + row(2) + col(2) + str_ptr(4) = 12 bytes
# But the field3 (u32 after ptr) belongs to the NEXT record's count...
#
# Let me look at the structure differently. Each ITEM in a menu seems to be:
#   u32 num_options  (count of value records that follow)
#   Then num_options × { u32 rgba, u16 row, u16 col, u32 str_ptr } = 12 bytes each
#
# And before the items there's a HEADER record for the menu page:
#   u32 num_items   (count of menu items on this page)
#   u32 ??? (might be record size or padding)
#   u32 rgba        (title color)
#   u16 row
#   u16 col  
#   u32 str_ptr     (title string)
#   u32 something

# Let me just do a smarter hex dump looking for pattern boundaries

print("=== Raw structure analysis - finding count/header boundaries ===")
print("=== Looking for small u32 values (counts) followed by color patterns ===\n")

# Scan the entire config area looking for structure
off = 0x0FF700
end_off = 0x0FFD60

while off < end_off:
    u32 = struct.unpack_from('<I', exe, off)[0]
    
    # Check if this looks like a count (small number)
    if u32 <= 0x20 and u32 > 0:
        # Show what follows
        ctx_size = min(48, end_off - off)
        chunk = exe[off:off+ctx_size]
        hex_s = ' '.join(f'{b:02X}' for b in chunk[:4])
        hex_rest = ' '.join(f'{b:02X}' for b in chunk[4:])
        
        # Try to see if next bytes form RGBA
        if off + 4 < end_off:
            next_u32 = struct.unpack_from('<I', exe, off + 4)[0]
            if (next_u32 >> 24) == 0xFF:  # alpha=0xFF
                # This is count + start of color records
                r = next_u32 & 0xFF
                g = (next_u32 >> 8) & 0xFF
                b2 = (next_u32 >> 16) & 0xFF
                print(f"  0x{off:06X}: COUNT={u32}  → RGBA({r},{g},{b2})")
                
                # Now read count × 12-byte records
                rec_off = off + 4
                for i in range(u32):
                    if rec_off + 12 > len(exe):
                        break
                    rgba = struct.unpack_from('<I', exe, rec_off)[0]
                    row = struct.unpack_from('<H', exe, rec_off + 4)[0]
                    col = struct.unpack_from('<H', exe, rec_off + 6)[0]
                    ptr = struct.unpack_from('<I', exe, rec_off + 8)[0]
                    
                    alpha = (rgba >> 24) & 0xFF
                    r = rgba & 0xFF
                    g = (rgba >> 8) & 0xFF
                    b2 = (rgba >> 16) & 0xFF
                    
                    if alpha == 0xFF and (ptr >> 24) == 0x8C:
                        str_off = sh4_to_file(ptr)
                        if 0 <= str_off < len(exe):
                            s = read_string(str_off)
                            print(f"    [{i}] 0x{rec_off:06X}: ({r},{g},{b2}) r={row} c={col} [{s!r}]")
                        else:
                            print(f"    [{i}] 0x{rec_off:06X}: ({r},{g},{b2}) r={row} c={col} ptr=0x{ptr:08X} (OOB)")
                    else:
                        hex_rec = ' '.join(f'{x:02X}' for x in exe[rec_off:rec_off+12])
                        print(f"    [{i}] 0x{rec_off:06X}: {hex_rec}  (non-standard)")
                    
                    rec_off += 12
                
                off = rec_off  # skip past the records
                continue
            else:
                # Count followed by non-color - might be header
                hex_line = ' '.join(f'{b:02X}' for b in chunk[:20])
                # Check if this is a larger header structure
                if off + 8 < end_off:
                    third = struct.unpack_from('<I', exe, off + 8)[0]
                    if (third >> 24) == 0xFF:
                        # Header: count, ???, RGBA, row, col, str_ptr
                        rgba2 = third
                        r = rgba2 & 0xFF
                        g = (rgba2 >> 8) & 0xFF
                        b2 = (rgba2 >> 16) & 0xFF
                        row = struct.unpack_from('<H', exe, off + 12)[0]
                        col = struct.unpack_from('<H', exe, off + 14)[0]
                        ptr = struct.unpack_from('<I', exe, off + 16)[0]
                        if (ptr >> 24) == 0x8C:
                            str_off = sh4_to_file(ptr)
                            if 0 <= str_off < len(exe):
                                s = read_string(str_off)
                                print(f"\n  0x{off:06X}: HEADER count={u32} pad=0x{struct.unpack_from('<I', exe, off+4)[0]:08X}"
                                      f"  RGBA({r},{g},{b2}) r={row} c={col} [{s!r}]")
                                off += 20
                                continue
                    
                print(f"  0x{off:06X}: u32={u32}   {hex_line}")
    
    off += 4

# Strings area
print(f"\n\n=== ALL Strings in config area (0x0FFD60-0x100060) ===")
off = 0x0FFD60
while off < 0x100060:
    # Look for printable string
    if exe[off] >= 0x20 and exe[off] < 0x7F:
        s = read_string(off, 48)
        if len(s) >= 2:
            print(f"  0x{off:06X} (SH4=0x{off + BASE:08X}): {s!r}")
            off += len(s) + 1
            # Align to even?
            while off < 0x100060 and exe[off] == 0:
                off += 1
            continue
    off += 1
