#!/usr/bin/env python3
"""
Understand the descriptor table structure and how value lists work.
Key finding: the descriptor table pairs (value_ptr, SRAM_ptr) for each menu item.
The value_ptr points to the START of the value records for that item.
The "count" before value records might refer to something else.
"""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def sh4_to_file(a): return a - BASE
def file_to_sh4(o): return o + BASE
def read_u32(off): return struct.unpack_from('<I', exe, off)[0]
def read_u16(off): return struct.unpack_from('<H', exe, off)[0]

def read_string(off, max_len=48):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

# The descriptor table for GS is at 0x04BEF0-0x04BFC8
# Pattern: for GAME SETTINGS with SRAM backing:
#   ptr_to_value_list_count, ptr_to_page_title, 
#   then for each item: ptr_to_value_start, ptr_to_sram
# But actually looking at it more carefully:

# 0x04BEF0: -> 0x0FF614 [PLAY TIME values count header]
# 0x04BEF4: -> 0x0FF574 [GS P1 PAGE TITLE] 
# 0x04BEF8: -> 0x179229 [SRAM/data]
# 0x04BEFC: -> 0x0FF618 [first PLAY TIME value record]
# 0x04BF00: -> 0x17922A [SRAM/data]
# 0x04BF04: -> 0x0FF66C [first HOW TO PLAY value record]
# ...

# So the pattern is:
# [ptr_to_count_header] [ptr_to_page] [sram_ptr] 
# [ptr_to_val_1_start] [sram_ptr]
# [ptr_to_val_2_start] [sram_ptr]
# ...

# But wait, the initial descriptor entries at 0x04BD18 point to:
# 0x04BD18: -> 0x0FF614  = count=10 for PLAY TIME (P1)
# 0x04BD1C: -> 0x0FF854  = count=9 for P2 value area
# 0x04BD20: -> 0x0FF998  = count=7 for BUTTON SETTINGS value area
# 0x04BD24: -> 0x0FFB80  = count=4 for TIME RELEASE RELEASE TYPE values

# These are GLOBAL POINTERS to each sub-page's value count header.
# Let me trace the value counts:

# Value count at each referenced location:
targets = [
    (0x0FF614, "PLAY TIME values (P1)"),
    (0x0FF668, "HOW TO PLAY values (P1)"),
    (0x0FF68C, "DIFFICULTY values"),
    (0x0FF710, "VERSUS LIMIT values"),
    (0x0FF754, "CONTINUE values"),
    (0x0FF778, "CONT.SERVICE values"),
    (0x0FF79C, "BLOOD values"),
    (0x0FF854, "P2 item 1 values"),
    (0x0FF878, "P2 item 2 values"),
    (0x0FF89C, "P2 item 3 values"),
    (0x0FF8E0, "P2 item 4 values"),
    (0x0FF998, "BUTTON A values"),
    (0x0FFB80, "RELEASE TYPE values"),
]

print("=== Value list counts (first u32 at each location) ===\n")
for off, name in targets:
    count = read_u32(off)
    # Count the actual value records that follow
    actual_count = 0
    pos = off + 4
    while pos < len(exe):
        recsize = read_u32(pos)
        if recsize != 0x08:
            break
        actual_count += 1
        pos += 16
    next_count = read_u32(pos) if pos < len(exe) else 0
    print(f"  0x{off:06X}: count={count:2d}  actual_records={actual_count:2d}  "
          f"next_u32_at_0x{pos:06X}={next_count}  [{name}]")

# Now let me follow the descriptor table pairs and understand the linkage
# The descriptor at 0x04BEF0 onwards has this pattern:
#   For each PAGE:
#     ptr_to_first_value_count  - the count header for the first item's values
#     ptr_to_page_title_record  - the page title/header
#   Then for each ITEM on the page (in order):
#     ptr_to_sram_variable      - where in SRAM this setting is stored
#     ptr_to_value_start        - first value record for this item

print("\n=== GS P1 linkage from descriptor table ===")
# 0x04BEF0: ptr to first value count (PLAY TIME)
# 0x04BEF4: ptr to page title
d_off = 0x04BEF0

first_val = sh4_to_file(read_u32(d_off))
page_title = sh4_to_file(read_u32(d_off + 4))
print(f"  First value count: 0x{first_val:06X}")
print(f"  Page title: 0x{page_title:06X}")

# Then alternating pairs: sram_ptr, value_start
d_off += 8
items_p1 = [">NEXT PAGE", "PLAY TIME", "HOW TO PLAY", "DIFFICULTY",
            "VERSUS LIMIT", "CONTINUE", "CONT.SERVICE", "BLOOD", "SAVE&EXIT"]

for i in range(len(items_p1)):
    if d_off + 8 > 0x04BF30:
        break
    sram_ptr = read_u32(d_off)
    val_ptr = read_u32(d_off + 4)
    
    sram_off = sh4_to_file(sram_ptr) if (sram_ptr >> 24) == 0x8C else 0
    val_off = sh4_to_file(val_ptr) if (val_ptr >> 24) == 0x8C else 0
    
    # Check what's at val_off
    val_desc = ""
    if 0 < val_off < len(exe):
        first_u32 = read_u32(val_off)
        if first_u32 == 0x08:
            # It's a value record start
            rgba = read_u32(val_off + 4)
            row = read_u16(val_off + 8)
            col = read_u16(val_off + 10)
            ptr = read_u32(val_off + 12)
            if (ptr >> 24) == 0x8C:
                s = read_string(sh4_to_file(ptr))
                val_desc = f"[{s}]"
        elif first_u32 <= 20:
            val_desc = f"[count={first_u32}]"
    
    print(f"  [{items_p1[i]:16s}]  sram=0x{sram_off:06X}  val=0x{val_off:06X}  {val_desc}")
    d_off += 8

# P2 linkage
print(f"\n=== GS P2 linkage at 0x{d_off:06X} ===")
first_val = sh4_to_file(read_u32(d_off))
page_title = sh4_to_file(read_u32(d_off + 4))
print(f"  First value count: 0x{first_val:06X} (count={read_u32(first_val)})")
print(f"  Page title: 0x{page_title:06X}")

d_off += 8
items_p2 = [">NEXT PAGE", "FLASH", "VS MODE", "BGM VOLUME", "SE VOLUME",
            "BUTTON SETTINGS", "RETURN TO FACTORY", "SAVE&EXIT"]

for i in range(len(items_p2)):
    if d_off + 8 > 0x04BFC0:
        break
    v1 = read_u32(d_off)
    v2 = read_u32(d_off + 4)
    
    v1_off = sh4_to_file(v1) if (v1 >> 24) == 0x8C else 0
    v2_off = sh4_to_file(v2) if (v2 >> 24) == 0x8C else 0
    
    desc1 = ""
    desc2 = ""
    if 0 < v1_off < len(exe):
        fv = read_u32(v1_off)
        if fv == 0x08:
            p = read_u32(v1_off + 12)
            if (p >> 24) == 0x8C:
                desc1 = f"[{read_string(sh4_to_file(p))}]"
        elif fv <= 20:
            desc1 = f"[count={fv}]"
        else:
            desc1 = f"[data=0x{fv:08X}]"
    if 0 < v2_off < len(exe):
        fv = read_u32(v2_off)
        if fv == 0x08:
            p = read_u32(v2_off + 12)
            if (p >> 24) == 0x8C:
                desc2 = f"[{read_string(sh4_to_file(p))}]"
        elif fv <= 20:
            desc2 = f"[count={fv}]"
        elif fv == 0x10:
            desc2 = "[PAGE_TITLE]"
        else:
            desc2 = f"[data=0x{fv:08X}]"
    
    print(f"  [{items_p2[i]:20s}]  0x{v1_off:06X} {desc1:20s}  0x{v2_off:06X} {desc2}")
    d_off += 8

print(f"\n=== End of descriptor at 0x{d_off:06X} ===")
raw = ' '.join(f'{b:02X}' for b in exe[d_off:d_off+16])
print(f"  Next bytes: {raw}")
