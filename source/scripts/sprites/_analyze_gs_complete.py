#!/usr/bin/env python3
"""
Complete game_settings menu structure map.

Record types:
  VALUE OPTION: [u32 recsize=8] [u32 RGBA] [u16 row] [u16 col] [u32 str_ptr]  = 16 bytes
  VALUE LIST:   [u32 num_options] followed by num_options × VALUE OPTIONs
  PAGE HEADER:  [u32 num_lines] [u32 recsize=0x10] [u32 RGBA] [u16 row] [u16 col] [u32 title_ptr]
                followed by num_lines × [u32 recsize=8] [u32 RGBA] [u16 row] [u16 col] [u32 str_ptr]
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

def read_u16(off):
    return struct.unpack_from('<H', exe, off)[0]

def parse_value_option(off):
    """Parse a single value option record (16 bytes)."""
    recsize = read_u32(off)
    rgba = read_u32(off + 4)
    row = read_u16(off + 8)
    col = read_u16(off + 10)
    ptr = read_u32(off + 12)
    alpha = (rgba >> 24) & 0xFF
    r = rgba & 0xFF
    g = (rgba >> 8) & 0xFF
    b = (rgba >> 16) & 0xFF
    s = ""
    if (ptr >> 24) == 0x8C:
        fo = sh4_to_file(ptr)
        if 0 <= fo < len(exe) and exe[fo] >= 0x20:
            s = read_string(fo, 32)
    return recsize, r, g, b, alpha, row, col, ptr, s

def parse_value_list(off, indent="    "):
    """Parse a value list starting at off. Returns next offset."""
    num_options = read_u32(off)
    off += 4
    print(f"{indent}VALUES ({num_options} options):")
    for i in range(num_options):
        recsize, r, g, b, alpha, row, col, ptr, s = parse_value_option(off)
        print(f"{indent}  [{i}] 0x{off:06X}: rec={recsize} ({r},{g},{b}) r={row} c={col} [{s}]")
        off += 16
    return off

def parse_page(off, indent="  "):
    """Parse a page header + its items. Returns next offset."""
    num_lines = read_u32(off)
    recsize = read_u32(off + 4)
    rgba = read_u32(off + 8)
    row = read_u16(off + 12)
    col = read_u16(off + 14)
    ptr = read_u32(off + 16)
    
    alpha = (rgba >> 24) & 0xFF
    r = rgba & 0xFF
    g = (rgba >> 8) & 0xFF
    b = (rgba >> 16) & 0xFF
    
    s = ""
    if (ptr >> 24) == 0x8C:
        fo = sh4_to_file(ptr)
        if 0 <= fo < len(exe) and exe[fo] >= 0x20:
            s = read_string(fo, 32)
    
    print(f"\n{indent}PAGE 0x{off:06X}: [{s}]  items={num_lines} rec=0x{recsize:X} ({r},{g},{b}) r={row} c={col}")
    
    off += 20  # skip header
    
    # Read items
    for i in range(num_lines):
        recsize2, r2, g2, b2, alpha2, row2, col2, ptr2, s2 = parse_value_option(off)
        print(f"{indent}  item[{i}] 0x{off:06X}: rec={recsize2} ({r2},{g2},{b2}) r={row2} c={col2} [{s2}]")
        off += 16
    
    return off

# Parse the complete GAME SETTINGS structure from 0x0FF4.. to find the real start
# We know the first set starts at 0x0FF574

# First, find what's at/before 0x0FF474
print("=== Looking for the true start of game settings data ===\n")

# The descriptor at 0x04BEF4 has: 0x8C10F474 → 0x0FF574
# That's the GS P1 page at 0x0FF574 (items=16... wait, let me check)
# Actually 0x8C10F474 => file offset = 0x8C10F474 - 0x8C00FF00 = 0x0FF574
# Let me read the data at 0x0FF574
print(f"At 0x0FF574: num_lines={read_u32(0x0FF574)}, recsize=0x{read_u32(0x0FF578):X}")

# Actually let me step back. The reference at 0x04BEF4 points to 0x0FF574.
# 0x0FF574 = {16, 0x10, (0,192,0), r=1, c=4, "GAME SETTINGS "}
# 16 items in the list! That's the PAGE1 with all its items.

# Let me parse it properly
print("\n=== GAME SETTINGS PAGE 1 (first instance, 0x0FF574) ===")
off = parse_page(0x0FF574)

# Now parse the value lists that follow
print(f"\n=== Value lists for PAGE 1 items (starting at 0x{off:06X}) ===")

# PLAY TIME values
print(f"\n--- PLAY TIME values ---")
off = parse_value_list(off)

# HOW TO PLAY values (OFF/ON)
print(f"\n--- HOW TO PLAY values ---")
off = parse_value_list(off)

# DIFFICULTY values (1-8)
print(f"\n--- DIFFICULTY values ---")
off = parse_value_list(off)

# VERSUS LIMIT values
print(f"\n--- VERSUS LIMIT values ---")
off = parse_value_list(off)

# CONTINUE values (OFF/ON)
print(f"\n--- CONTINUE values ---")
off = parse_value_list(off)

# CONT.SERVICE values (OFF/ON)
print(f"\n--- CONT.SERVICE values ---")
off = parse_value_list(off)

# BLOOD values (OFF/ON)
print(f"\n--- BLOOD values ---")
off = parse_value_list(off)

print(f"\n=== PAGE 2 header should be at 0x{off:06X} ===")

# There was "n=2" at 0x0FF7C0. Let me see what's there
off = parse_page(off)

# Parse its value lists
# Items from P2: >NEXT PAGE, FLASH, VS MODE, BGM VOLUME, SE VOLUME,
# BUTTON SETTINGS, RETURN TO FACTORY SETTINGS, SAVE&EXIT
# Wait, the page says items=2 which seems wrong. Let me check the raw data
print(f"\n--- P2 value lists starting at 0x{off:06X} ---")

# Actually wait, let me re-check the P1 page. It said 16 items.
# Let me also look at what the P2 header count really is
print(f"\n=== Checking P2 header at 0x0FF7C0 ===")
print(f"  num_lines = {read_u32(0x0FF7C0)}")
print(f"  recsize   = 0x{read_u32(0x0FF7C4):X}")
print(f"  next u32s  = {read_u32(0x0FF7C8):08X} {read_u32(0x0FF7CC):08X}")

# Actually, 0x0FF7C0 says: 02 00 00 00 10 00 00 00 00 C0 00 FF 01 00 04 00 60 FC 10 8C
# items=2, pad=0x10, green, r=1, c=4, "GAME SETTINGS "
# Hmm, only 2 items. But it's "GAME SETTINGS" with items=2...

# Let me look at what the descriptor table says about the page linkage
print("\n\n=== Descriptor entries for GS P1 ===")
# From the descriptor table, the structure seems to be:
# Alternating: ptr_to_value_list, ptr_to_page/item, misc_ptr, ...
# At 0x04BEF0: 0x8C10F514 → 0x0FF614  (PLAY TIME values, count=10... wait that's 0x0A=10)
# At 0x04BEF4: 0x8C10F474 → 0x0FF574  (GS P1 page header, count=16)
# At 0x04BEF8: ...
# At 0x04BEFC: 0x8C10F518 → 0x0FF618  (HOW TO PLAY values... wait)

# Let me trace this more carefully. Let me dump 0x04BEF0 - 0x04C000 with decode
print("\n=== Decoded descriptor table 0x04BEF0 - 0x04C000 ===")
for doff in range(0x04BEF0, 0x04C000, 4):
    v = read_u32(doff)
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 <= fo < len(exe):
            # What's at the target?
            target_val = read_u32(fo)
            desc = ""
            if fo >= 0x0FF400 and fo < 0x100100:
                # Menu data area
                if target_val <= 20 and target_val > 0:
                    # Could be a list count
                    next_val = read_u32(fo + 4)
                    if next_val == 0x08:
                        desc = f"VALUE_LIST(count={target_val})"
                    elif next_val == 0x10:
                        desc = f"PAGE_HEADER(items={target_val})"
                    else:
                        desc = f"count?={target_val}, next=0x{next_val:X}"
                else:
                    desc = f"data=0x{target_val:08X}"
            else:
                desc = f"code/data=0x{target_val:08X}"
            print(f"  0x{doff:06X}: → 0x{fo:06X}  {desc}")
    else:
        print(f"  0x{doff:06X}: 0x{v:08X}")

# Now let me map the time_release value lists
print("\n\n=== TIME RELEASE complete structure ===")
# TIME RELEASE SETTINGS page at 0x0FFB3C
off = parse_page(0x0FFB3C)

# RELEASE TYPE values (TYPE 0-5)
print(f"\n--- RELEASE TYPE values ---")
off = parse_value_list(off)

# RELEASE CHARA values (progressive lists for 0-5 types)
# The types show increasing sets: NO CHARA, ADELHIDE, ADELHIDE+GAI, etc.
for i in range(6):
    print(f"\n--- RELEASE CHARA type {i} values ---")
    off = parse_value_list(off)

print(f"\n=== End of TIME RELEASE at 0x{off:06X} ===")
# Which brings us to the strings area at 0x0FFD60
