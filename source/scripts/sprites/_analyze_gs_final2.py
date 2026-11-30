#!/usr/bin/env python3
"""
Descriptor-driven parser for GAME SETTINGS / BUTTON SETTINGS / TIME RELEASE.

Structure discovered:
  PAGE:       [title 16B] [items × 16B each] [page_entry_count u32]
  VALUE LIST: [records × 16B each] [trailing_count u32]
  RECORD:     [u32 recsize=0x08(item)|0x10(title)] [u32 RGBA] [u16 row] [u16 col] [u32 str_ptr]

  Descriptor table at 0x04BEF0:
    Per page: [ptr pagecount] [ptr page_header]
    Per selectable item: [sram_addr] [ptr first_value_record]

  The trailing count after each value list equals the number of value records
  in that list. The page_entry_count appears once per page, right after the
  last page item and before the first value record.
"""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def s2f(a): return a - BASE
def f2s(o): return o + BASE
def u32(off): return struct.unpack_from('<I', exe, off)[0]
def u16(off): return struct.unpack_from('<H', exe, off)[0]

def rstr(off, mx=32):
    end = off
    while end < len(exe) and end < off + mx and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

def deref_str(ptr):
    if (ptr >> 24) == 0x8C:
        fo = s2f(ptr)
        if 0 <= fo < len(exe):
            return rstr(fo)
    return ""

def count_values_at(off):
    """Count consecutive value records (recsize=0x08) starting at off."""
    n = 0
    while u32(off + n * 16) == 0x08:
        n += 1
    return n


# ============================================================
# Parse descriptor table at 0x04BEF0
# ============================================================
def parse_descriptor_page(desc_off):
    """Parse one page's descriptor entries. Returns (page_info, desc_end_off)."""
    # First pair: (ptr_to_pagecount, ptr_to_page_header)
    pagecount_ptr = s2f(u32(desc_off))
    page_off = s2f(u32(desc_off + 4))
    pagecount = u32(pagecount_ptr)
    desc_off += 8

    # Parse page title
    title_recsize = u32(page_off)
    assert title_recsize == 0x10, f"Expected title recsize=0x10, got 0x{title_recsize:X}"
    title_str = deref_str(u32(page_off + 12))
    title_row = u16(page_off + 8)
    title_col = u16(page_off + 10)

    # Parse items (recsize=0x08)
    items = []
    pos = page_off + 16
    while u32(pos) == 0x08:
        items.append({
            'off': pos,
            'str': deref_str(u32(pos + 12)).rstrip(),
            'row': u16(pos + 8),
            'col': u16(pos + 10),
        })
        pos += 16

    # Verify page count
    assert pagecount == 1 + len(items), (
        f"Page count mismatch: {pagecount} != 1+{len(items)}")

    # Now parse descriptor pairs for selectable items
    # Selectable items have SRAM pointers; non-selectable (>NEXT PAGE, SAVE&EXIT,
    # NO SAVE&EXIT, RETURN TO FACTORY, BUTTON SETTINGS) are skipped
    non_selectable = {'>NEXT PAGE', 'SAVE&EXIT', 'NO SAVE&EXIT',
                      'RETURN TO FACTORY SETTINGS', 'BUTTON SETTINGS'}

    sel_items = []
    for item in items:
        if item['str'] in non_selectable:
            continue

        v0 = u32(desc_off)
        v1 = u32(desc_off + 4)

        # v0 might be SRAM addr or a sub-page pointer
        # v1 should be ptr to first value record
        if (v0 >> 24) == 0x8C:
            sram = s2f(v0)
            # Check if this points to SRAM-range (0x179xxx) or another page
            if sram >= 0x170000:
                is_sram = True
            else:
                is_sram = False
        else:
            sram = v0
            is_sram = False

        val_off = s2f(v1) if (v1 >> 24) == 0x8C else v1
        num_vals = count_values_at(val_off)

        vals = []
        for i in range(num_vals):
            voff = val_off + i * 16
            vals.append(deref_str(u32(voff + 12)))

        sel_items.append({
            'label': item['str'],
            'sram': sram if is_sram else None,
            'sram_raw': v0,
            'val_off': val_off,
            'num_vals': num_vals,
            'val_labels': vals,
        })
        desc_off += 8

    return {
        'title': title_str.rstrip(),
        'title_row': title_row,
        'title_col': title_col,
        'page_off': page_off,
        'pagecount': pagecount,
        'items': items,
        'sel_items': sel_items,
    }, desc_off


# ============================================================
# Parse all pages
# ============================================================
print("=" * 72)
print("GAME SETTINGS — COMPLETE TABLE STRUCTURE")
print("=" * 72)

desc_off = 0x04BEF0

# GS Page 1
p1, desc_off = parse_descriptor_page(desc_off)
print(f"\n{'─' * 72}")
print(f"PAGE: [{p1['title']}]  at 0x{p1['page_off']:06X}  "
      f"entries={p1['pagecount']}  row={p1['title_row']} col={p1['title_col']}")
print(f"{'─' * 72}")
for item in p1['items']:
    print(f"  [{item['str']:28s}]  row={item['row']:2d} col={item['col']:2d}  "
          f"@ 0x{item['off']:06X}")
print()
for si in p1['sel_items']:
    sram_str = f"SRAM 0x{si['sram']:06X}" if si['sram'] else "no SRAM"
    print(f"  {si['label']:18s}: {si['num_vals']} options  {sram_str}  "
          f"val@0x{si['val_off']:06X}")
    for i, v in enumerate(si['val_labels']):
        print(f"    [{i}] {v}")

# GS Page 2
p2, desc_off = parse_descriptor_page(desc_off)
print(f"\n{'─' * 72}")
print(f"PAGE: [{p2['title']}]  at 0x{p2['page_off']:06X}  "
      f"entries={p2['pagecount']}  row={p2['title_row']} col={p2['title_col']}")
print(f"{'─' * 72}")
for item in p2['items']:
    print(f"  [{item['str']:28s}]  row={item['row']:2d} col={item['col']:2d}  "
          f"@ 0x{item['off']:06X}")
print()
for si in p2['sel_items']:
    sram_str = f"SRAM 0x{si['sram']:06X}" if si['sram'] else "no SRAM"
    print(f"  {si['label']:18s}: {si['num_vals']} options  {sram_str}  "
          f"val@0x{si['val_off']:06X}")
    for i, v in enumerate(si['val_labels']):
        print(f"    [{i}] {v}")

# Button Settings
bs, desc_off = parse_descriptor_page(desc_off)
print(f"\n{'─' * 72}")
print(f"PAGE: [{bs['title']}]  at 0x{bs['page_off']:06X}  "
      f"entries={bs['pagecount']}  row={bs['title_row']} col={bs['title_col']}")
print(f"{'─' * 72}")
for item in bs['items']:
    print(f"  [{item['str']:28s}]  row={item['row']:2d} col={item['col']:2d}  "
          f"@ 0x{item['off']:06X}")
print()
for si in bs['sel_items']:
    sram_str = f"SRAM 0x{si['sram']:06X}" if si['sram'] else "no SRAM"
    print(f"  {si['label']:24s}: {si['num_vals']} options  {sram_str}  "
          f"val@0x{si['val_off']:06X}")
    for i, v in enumerate(si['val_labels']):
        print(f"    [{i}] {v}")

# Time Release
# The TR descriptor has a different structure: after the RELEASE TYPE item,
# RELEASE CHARA entries use (count_ptr, val_ptr) pairs instead of (sram, val).
# Let me handle this manually.
print(f"\n{'─' * 72}")
print(f"PAGE: TIME RELEASE SETTINGS (descriptor at 0x{desc_off:06X})")
print(f"{'─' * 72}")

# TR header
tr_pagecount_ptr = s2f(u32(desc_off))
tr_page_off = s2f(u32(desc_off + 4))
tr_pagecount = u32(tr_pagecount_ptr)
desc_off += 8

tr_title = deref_str(u32(tr_page_off + 12))
print(f"  Title: [{tr_title}]  entries={tr_pagecount}")

pos = tr_page_off + 16
items = []
while u32(pos) == 0x08:
    items.append({
        'off': pos,
        'str': deref_str(u32(pos + 12)).rstrip(),
        'row': u16(pos + 8),
        'col': u16(pos + 10),
    })
    pos += 16

for item in items:
    print(f"  [{item['str']:28s}]  row={item['row']:2d} col={item['col']:2d}")

# RELEASE TYPE: descriptor pair (sram, val)
sram_val = u32(desc_off)
val_ptr = u32(desc_off + 4)
sram_off = s2f(sram_val)
val_file = s2f(val_ptr)
num_vals = count_values_at(val_file)
desc_off += 8

print(f"\n  RELEASE TYPE: {num_vals} options  SRAM 0x{sram_off:06X}  val@0x{val_file:06X}")
for i in range(num_vals):
    v = deref_str(u32(val_file + i * 16 + 12))
    print(f"    [{i}] {v}")

# RELEASE CHARA slots: pairs (count_ptr, val_ptr) — NO sram address
# These define which characters are available at each release stage
print()
slot = 0
while desc_off < 0x04BFC8:
    v0 = u32(desc_off)
    v1 = u32(desc_off + 4)
    
    # Check if still in descriptor data (SH4 pointers)
    if (v0 >> 24) != 0x8C:
        break
    
    fo0 = s2f(v0)
    fo1 = s2f(v1)
    
    count = u32(fo0)
    num_vals = count_values_at(fo1)
    
    vals = []
    for i in range(num_vals):
        vals.append(deref_str(u32(fo1 + i * 16 + 12)))
    
    print(f"  RELEASE CHARA [{slot}]: {num_vals} options  "
          f"count@0x{fo0:06X}={count}  val@0x{fo1:06X}")
    for i, v in enumerate(vals):
        print(f"    [{i}] {v}")
    
    slot += 1
    desc_off += 8

# ============================================================
# Summary
# ============================================================
print(f"\n{'=' * 72}")
print("SUMMARY: SRAM Address Map")
print("=" * 72)
print()
print("  GS Page 1:")
for si in p1['sel_items']:
    if si['sram']:
        print(f"    0x{si['sram']:06X}: {si['label']} ({si['num_vals']} options)")
print("  GS Page 2:")
for si in p2['sel_items']:
    if si['sram']:
        print(f"    0x{si['sram']:06X}: {si['label']} ({si['num_vals']} options)")
print("  Button Settings:")
for si in bs['sel_items']:
    if si['sram']:
        print(f"    0x{si['sram']:06X}: {si['label']} ({si['num_vals']} options)")
print(f"  Time Release:")
print(f"    0x{sram_off:06X}: RELEASE TYPE ({num_vals} options)")
