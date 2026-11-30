#!/usr/bin/env python3
"""
Correct parser for the GAME SETTINGS / TIME RELEASE / BUTTON SETTINGS menu tables.

Structure (verified):
  PAGE TITLE:  [u32 recsize=0x10] [u32 RGBA] [u16 row] [u16 col] [u32 str_ptr]  = 16 bytes
  MENU ITEM:   [u32 recsize=0x08] [u32 RGBA] [u16 row] [u16 col] [u32 str_ptr]  = 16 bytes
  VALUE OPTION:[u32 recsize=0x08] [u32 RGBA] [u16 row] [u16 col] [u32 str_ptr]  = 16 bytes
  VALUE LIST:  N × VALUE_OPTIONs followed by [u32 trailing_count=N]

DESCRIPTOR TABLE (0x04BEF0+):
  For each page/submenu:
    [u32 ptr_to_page_entry_count]  ← points to trailing count of preceding list OR page entry count
    [u32 ptr_to_page_header]       ← points to page TITLE record
    For each selectable item with values:
      [u32 sram_address]           ← SH4 address of SRAM variable
      [u32 ptr_to_first_value]     ← points to first VALUE OPTION record

GLOBAL PAGE POINTERS (0x04BD18+):
  [u32 ptr_to_GS_P1_entry_count]  → 0x0FF614 (=10)
  [u32 ptr_to_GS_P2_entry_count]  → 0x0FF854 (=9)
  [u32 ptr_to_BS_entry_count]     → 0x0FF998 (=7)
  [u32 ptr_to_TR_entry_count]     → 0x0FFB80 (=4)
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

def read_string(off, max_len=32):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')


def parse_record(off):
    """Parse a single 16-byte menu record."""
    recsize = read_u32(off)
    rgba = read_u32(off + 4)
    row = read_u16(off + 8)
    col = read_u16(off + 10)
    ptr = read_u32(off + 12)
    s = ""
    if (ptr >> 24) == 0x8C:
        fo = sh4_to_file(ptr)
        if 0 <= fo < len(exe):
            s = read_string(fo)
    r = rgba & 0xFF
    g = (rgba >> 8) & 0xFF
    b = (rgba >> 16) & 0xFF
    a = (rgba >> 24) & 0xFF
    return recsize, (r, g, b, a), row, col, ptr, s


def parse_page_at(off):
    """Parse a page starting at off. Returns (page_info, items[], next_off)."""
    recsize, color, row, col, ptr, title = parse_record(off)
    assert recsize == 0x10, f"Expected TITLE recsize=0x10, got 0x{recsize:X} at 0x{off:06X}"
    
    items = []
    pos = off + 16
    while True:
        rs = read_u32(pos)
        if rs != 0x08:
            break
        _, color_i, row_i, col_i, ptr_i, s_i = parse_record(pos)
        items.append((pos, color_i, row_i, col_i, ptr_i, s_i))
        pos += 16
    
    return {
        'offset': off,
        'title': title,
        'color': color,
        'row': row,
        'col': col,
        'items': items,
        'end_off': pos,
    }


def parse_value_list_at(off):
    """Parse value records starting at off until a non-0x08 recsize.
    Returns (values[], trailing_count, next_off)."""
    values = []
    pos = off
    while True:
        rs = read_u32(pos)
        if rs != 0x08:
            break
        _, color, row, col, ptr, s = parse_record(pos)
        values.append((pos, color, row, col, ptr, s))
        pos += 16
    # The u32 at pos should be the trailing count
    trailing = read_u32(pos)
    return values, trailing, pos + 4


# ============================================================
# Parse the GAME SETTINGS structure
# ============================================================
print("=" * 70)
print("GAME SETTINGS TABLE STRUCTURE")
print("=" * 70)

# Descriptor table pointers
desc_start = 0x04BEF0
desc_p2_start = 0x04BF30
desc_bs_start = None  # will find
desc_tr_start = None  # will find

# --- PAGE 1 ---
p1_count_ptr = sh4_to_file(read_u32(desc_start))
p1_page_ptr = sh4_to_file(read_u32(desc_start + 4))
p1_count = read_u32(p1_count_ptr)

print(f"\n--- GAME SETTINGS PAGE 1 ---")
print(f"  Page entries count: {p1_count} (at 0x{p1_count_ptr:06X})")
print(f"  Page header: 0x{p1_page_ptr:06X}")

page1 = parse_page_at(p1_page_ptr)
print(f"  Title: [{page1['title']}]  row={page1['row']} col={page1['col']}")
print(f"  Items ({len(page1['items'])}):")
for i, (off, color, row, col, ptr, s) in enumerate(page1['items']):
    print(f"    [{i}] 0x{off:06X}: [{s:20s}]  row={row:2d} col={col:2d}")

# Parse value lists for P1
print(f"\n  Value lists:")
desc_off = desc_start + 8  # skip (count_ptr, page_ptr)
selectable_p1 = []  # items with values (skip >NEXT PAGE and SAVE&EXIT)

pos = page1['end_off']  # after page items, value records start here
item_labels = [item[5].strip() for item in page1['items']]
# Remove non-selectable items
sel_labels = [l for l in item_labels if l not in ('>NEXT PAGE', 'SAVE&EXIT')]

for i, label in enumerate(sel_labels):
    sram_val = read_u32(desc_off)
    val_ptr_val = read_u32(desc_off + 4)
    sram_off = sh4_to_file(sram_val) if (sram_val >> 24) == 0x8C else sram_val
    val_file = sh4_to_file(val_ptr_val) if (val_ptr_val >> 24) == 0x8C else val_ptr_val
    
    values, trailing, next_pos = parse_value_list_at(pos)
    
    val_strs = [v[5] for v in values]
    print(f"    {label:18s}: {len(values)} options  trail={trailing}  "
          f"sram=0x{sram_off:06X}  [{', '.join(val_strs)}]")
    
    selectable_p1.append({
        'label': label,
        'sram': sram_off,
        'values': values,
        'trailing': trailing,
    })
    
    pos = next_pos
    desc_off += 8

# --- PAGE 2 ---
print(f"\n--- GAME SETTINGS PAGE 2 ---")
p2_count_ptr = sh4_to_file(read_u32(desc_p2_start))
p2_page_ptr = sh4_to_file(read_u32(desc_p2_start + 4))
p2_count = read_u32(p2_count_ptr)

print(f"  Page entries count: {p2_count} (at 0x{p2_count_ptr:06X})")
print(f"  Page header: 0x{p2_page_ptr:06X}")

page2 = parse_page_at(p2_page_ptr)
print(f"  Title: [{page2['title']}]  row={page2['row']} col={page2['col']}")
print(f"  Items ({len(page2['items'])}):")
for i, (off, color, row, col, ptr, s) in enumerate(page2['items']):
    print(f"    [{i}] 0x{off:06X}: [{s:20s}]  row={row:2d} col={col:2d}")

desc_off = desc_p2_start + 8
pos = page2['end_off']
sel_labels_p2 = [item[5].strip() for item in page2['items'] 
                 if item[5].strip() not in ('>NEXT PAGE', 'SAVE&EXIT', 
                                            'BUTTON SETTINGS', 'RETURN TO FACTORY SETTINGS')]

print(f"\n  Value lists:")
for label in sel_labels_p2:
    sram_val = read_u32(desc_off)
    val_ptr_val = read_u32(desc_off + 4)
    sram_off = sh4_to_file(sram_val) if (sram_val >> 24) == 0x8C else sram_val
    
    values, trailing, next_pos = parse_value_list_at(pos)
    val_strs = [v[5] for v in values]
    print(f"    {label:18s}: {len(values)} options  trail={trailing}  "
          f"sram=0x{sram_off:06X}  [{', '.join(val_strs)}]")
    
    pos = next_pos
    desc_off += 8

# Continue to find BUTTON SETTINGS
print(f"\n--- BUTTON SETTINGS ---")
# After P2 values, we should find BS page
# The BS count is at 0x0FF998 from the global pointers
# BS descriptor continues from the P2 descriptor
# Find BS page header

# Let's just parse what's at pos
print(f"  Continuing from 0x{pos:06X}")
# Check if there's a BS page
# Actually, looking at the descriptor continuation...
# Let me parse from the known offsets

# BS page at 0x0FF928 (based on descriptor analysis)
# Actually let me just scan forward for the next page title (recsize=0x10)
bs_search = pos
while bs_search < 0x100000:
    rs = read_u32(bs_search)
    if rs == 0x10:
        # Check if this looks like a page title
        ptr = read_u32(bs_search + 12)
        if (ptr >> 24) == 0x8C:
            s = read_string(sh4_to_file(ptr))
            if s.startswith("BUTTON") or s.startswith("GAME") or s.startswith("TIME"):
                print(f"  Found page title at 0x{bs_search:06X}: [{s}]")
                break
    bs_search += 4

if bs_search < 0x100000:
    bs_page = parse_page_at(bs_search)
    print(f"  Title: [{bs_page['title']}]  Items: {len(bs_page['items'])}")
    for i, (off, color, row, col, ptr, s) in enumerate(bs_page['items']):
        print(f"    [{i}] 0x{off:06X}: [{s:20s}]  row={row:2d} col={col:2d}")
    
    pos = bs_page['end_off']
    print(f"\n  BS Value lists:")
    bs_sel = [item[5].strip() for item in bs_page['items'] 
              if item[5].strip() not in ('SAVE&EXIT',)]
    for label in bs_sel:
        values, trailing, next_pos = parse_value_list_at(pos)
        val_strs = [v[5] for v in values]
        print(f"    {label:24s}: {len(values)} options  trail={trailing}  [{', '.join(val_strs)}]")
        pos = next_pos

# --- TIME RELEASE ---
print(f"\n--- TIME RELEASE SETTINGS ---")
# TR page at 0x0FFB40 from the _trace_timerelease.py analysis
tr_search = pos
while tr_search < 0x100000:
    rs = read_u32(tr_search)
    if rs == 0x10:
        ptr = read_u32(tr_search + 12)
        if (ptr >> 24) == 0x8C:
            s = read_string(sh4_to_file(ptr))
            if 'TIME' in s or 'RELEASE' in s:
                print(f"  Found page title at 0x{tr_search:06X}: [{s}]")
                break
    tr_search += 4

if tr_search < 0x100000:
    tr_page = parse_page_at(tr_search)
    print(f"  Title: [{tr_page['title']}]  Items: {len(tr_page['items'])}")
    for i, (off, color, row, col, ptr, s) in enumerate(tr_page['items']):
        print(f"    [{i}] 0x{off:06X}: [{s:20s}]  row={row:2d} col={col:2d}")
    
    pos = tr_page['end_off']
    print(f"\n  TR Value lists:")
    # RELEASE TYPE has 6 options (TYPE 0-5)
    # RELEASE CHARA slots follow
    values, trailing, next_pos = parse_value_list_at(pos)
    val_strs = [v[5] for v in values]
    print(f"    RELEASE TYPE      : {len(values)} options  trail={trailing}  [{', '.join(val_strs)}]")
    pos = next_pos
    
    # RELEASE CHARA slots (there are 6, with increasing options)
    for slot in range(6):
        values, trailing, next_pos = parse_value_list_at(pos)
        val_strs = [v[5] for v in values]
        print(f"    RELEASE CHARA [{slot}] : {len(values)} options  trail={trailing}  [{', '.join(val_strs)}]")
        pos = next_pos


# ============================================================
# Summary: Descriptor table complete dump
# ============================================================
print(f"\n{'=' * 70}")
print("DESCRIPTOR TABLE (0x04BEF0 - 0x04BFC8)")
print("=" * 70)

off = 0x04BEF0
sections = [
    ("GS P1", 8 + 7*8),   # header(8) + 7 items with values
    ("GS P2", 8 + 4*8),   # header(8) + 4 items with values (FLASH, VS MODE, BGM VOL, SE VOL)
    ("BS",    8 + 5*8),    # header(8) + 5 button items
    ("TR",    8 + 1*8 + 6*8*1),  # header(8) + 1 RELEASE TYPE + variable CHARA slots
]

while off < 0x04BFC8:
    v = read_u32(off)
    desc = ""
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 <= fo < len(exe):
            fv = read_u32(fo)
            if fv == 0x10:
                desc = f"→ PAGE_TITLE at 0x{fo:06X}"
            elif fv == 0x08:
                p = read_u32(fo + 12)
                if (p >> 24) == 0x8C:
                    desc = f"→ VALUE [{read_string(sh4_to_file(p))}] at 0x{fo:06X}"
            elif fv <= 20:
                desc = f"→ count={fv} at 0x{fo:06X}"
            elif fo >= 0x170000:
                desc = f"→ SRAM 0x{fo:06X}"
            else:
                desc = f"→ data=0x{fv:08X} at 0x{fo:06X}"
    else:
        desc = f"literal=0x{v:08X}"
    
    print(f"  0x{off:06X}: 0x{v:08X}  {desc}")
    off += 4
