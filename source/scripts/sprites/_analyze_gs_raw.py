#!/usr/bin/env python3
"""Raw dump of the descriptor table to understand the SRAM address pattern."""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def r32(o): return struct.unpack_from('<I', exe, o)[0]
def r16(o): return struct.unpack_from('<H', exe, o)[0]
def rstr(off, max_len=48):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

# Raw u32 dump of descriptor table
print("=== Descriptor table raw u32 values 0x04BEF0 - 0x04BFC8 ===")
for off in range(0x04BEF0, 0x04BFC8, 4):
    v = r32(off)
    idx = (off - 0x04BEF0) // 4
    desc = ""
    if 0x8C0FF000 <= v <= 0x8C200000:
        fo = v - BASE
        # What's at file offset?
        fv = r32(fo)
        if fv == 0x10:
            # page title record
            p = r32(fo + 12)
            s = rstr(p - BASE) if 0x8C000000 <= p <= 0x8D000000 else "?"
            desc = f"-> file:0x{fo:06X} [PAGE: {s}]"
        elif fv == 0x08:
            # value record
            p = r32(fo + 12)
            s = rstr(p - BASE) if 0x8C000000 <= p <= 0x8D000000 else "?"
            desc = f"-> file:0x{fo:06X} [VAL: {s}]"
        elif fv <= 20:
            desc = f"-> file:0x{fo:06X} [count={fv}]"
        else:
            desc = f"-> file:0x{fo:06X} [data=0x{fv:08X}]"
    elif v < 0x00200000:
        desc = f"small: 0x{v:06X}"
    print(f"  [{idx:3d}] 0x{off:06X}: 0x{v:08X}  {desc}")

# Now figure out what SRAM addresses mean
# The P1 items had sram values: 0x179229-0x17922F
# These are too big for NVMEM (128KB = 0x20000)
# But they could be SXA framework internal variable IDs

# Check the relationship between "count" and next value list
print("\n=== CORRECTED value list analysis ===")
# Let's try: the initial "count" might be the TOTAL number of records
# across ALL value lists for that page. OR it might be something else entirely.

# GS P1 items that have values (excluding >NEXT PAGE and SAVE&EXIT):
# PLAY TIME, HOW TO PLAY, DIFFICULTY, VERSUS LIMIT, CONTINUE, CONT.SERVICE, BLOOD = 7 items
# Count at 0x0FF614 = 10
# 5 + 2 + 8 + 4 + 2 + 2 + 2 = 25 total value records... doesn't match 10

# What if count is the number of ITEMS (not values)?
# P1 has 9 items (including NEXT PAGE and SAVE&EXIT)... doesn't match 10

# What if count is the default value index for the FIRST item?
# PLAY TIME default is NORMAL (index 2)... 10 != 2

# What if the "count" is actually used for something else entirely?
# Let me look at what the code does with it

# Actually, let's re-examine. The descriptor table says:
# [0] 0x04BEF0: -> file:0x0FF614 [count=10]   <- first value count
# [1] 0x04BEF4: -> file:0x0FF574 [PAGE TITLE]  <- page title
# Then pairs...

# BUT WAIT - count=10 at 0x0FF614. What's at the NEXT 4 bytes past the count?
# 0x0FF618: value record SLOW (recsize=0x08)
# so count=10 means... let me count ALL 16-byte records from 0x0FF618 until 0x0FF7C0:
total_recs = 0
pos = 0x0FF618
while pos < 0x0FF7C0:
    rs = r32(pos)
    if rs not in (0x08, 0x10):
        # Not a record - probably a count for next list
        pos += 4
        continue
    total_recs += 1
    pos += 16

print(f"Total 16-byte records from 0x0FF618 to 0x0FF7C0: {total_recs}")

# Let's trace MORE carefully:
print("\n=== Byte-by-byte value list trace for P1 ===")
pos = 0x0FF614
while pos < 0x0FF7C0:
    v = r32(pos)
    if v == 0x08:
        # value record
        rgba = r32(pos+4)
        row = r16(pos+8)
        col = r16(pos+10)
        p = r32(pos+12)
        s = rstr(p - BASE) if 0x8C000000 <= p <= 0x8D000000 else "?"
        print(f"  0x{pos:06X}: REC type=0x08 row={row} col={col} [{s}]")
        pos += 16
    elif v == 0x10:
        # page title - shouldn't be here unless we ran past
        rgba = r32(pos+4)
        row = r16(pos+8)
        col = r16(pos+10)
        p = r32(pos+12)
        s = rstr(p - BASE) if 0x8C000000 <= p <= 0x8D000000 else "?"
        print(f"  0x{pos:06X}: PAGE type=0x10 row={row} col={col} [{s}]")
        pos += 16
    else:
        print(f"  0x{pos:06X}: U32 = {v} (0x{v:08X})")
        pos += 4

# Now count only VALUE records (type=0x08) between counts
print("\n=== P1 value groups: count + records ===")
pos = 0x0FF614
group = 0
while pos < 0x0FF7C0:
    cnt = r32(pos)
    if cnt > 20 or cnt == 0x08:
        break
    print(f"  Group {group}: count={cnt} at 0x{pos:06X}")
    pos += 4
    rec_count = 0
    while pos < 0x0FF7C0:
        v = r32(pos)
        if v != 0x08:
            break
        p = r32(pos + 12)
        s = rstr(p - BASE) if 0x8C000000 <= p <= 0x8D000000 else "?"
        print(f"    [{rec_count}] {s}")
        rec_count += 1
        pos += 16
    print(f"    -> {rec_count} records")
    group += 1

# Let's also look at the SRAM addresses for P1
# These were: 0x179229, 0x17922A, 0x17922B, 0x17922C, 0x17922D, 0x17922E, 0x17922F
# They're sequential! 0x179229 + 0..6
# So SRAM base for GS P1 = 0x179229
# And each consecutive setting is +1 byte

# For P2: 0x179230, 0x179231, 0x179232, 0x179233
# So P2 starts at 0x179230, also +1 per setting
# P1 has 7 settings (0x29-0x2F), P2 starts at 0x30

# These might be SXA NVMEM variable indices, NOT raw memory addresses
# In SXA framework, settings might be stored as an array of bytes
# at some base address, and these values are indices into that array

print("\n=== SRAM address analysis ===")
# From descriptor table for P1: entries at [2..15]
sram_addrs = []
for i in range(0, 7):
    off = 0x04BEF8 + i * 8
    sram = r32(off)
    val_ptr = r32(off + 4)
    sram_addrs.append(sram)
    print(f"  P1 item {i}: SRAM=0x{sram:08X} val_ptr=0x{val_ptr:08X}")

print()
for i in range(len(sram_addrs)-1):
    diff = sram_addrs[i+1] - sram_addrs[i]
    print(f"  P1 SRAM diff [{i}→{i+1}]: {diff}")

# P2
p2_base = 0x04BF38  # past header (0x04BF30 + 8)
print()
sram_addrs_p2 = []
for i in range(0, 6):
    off = p2_base + i * 8
    if off + 8 > 0x04BFC8:
        break
    sram = r32(off)
    val_ptr = r32(off + 4)
    sram_addrs_p2.append(sram)
    print(f"  P2 item {i}: SRAM=0x{sram:08X} val_ptr=0x{val_ptr:08X}")

print()
for i in range(len(sram_addrs_p2)-1):
    diff = sram_addrs_p2[i+1] - sram_addrs_p2[i]
    print(f"  P2 SRAM diff [{i}→{i+1}]: {diff}")

# Let's check if the sram addresses correspond to the nvmem offsets
# that changed between locked/unlocked saves
# We know offsets 0x0068-0x0072 changed in nvmem
# SRAM base for these might be:
# If SXA stores settings starting at some nvmem offset, we need to find the mapping
# 0x179229 - some_base = nvmem_offset_of_first_gs_setting

# Check: are there references to 0x179229 or similar patterns in the exe?
print("\n=== Searching for SRAM base pattern ===")
target = struct.pack('<I', 0x179229)
hits = []
off = 0
while off < len(exe):
    idx = exe.find(target, off)
    if idx == -1:
        break
    hits.append(idx)
    off = idx + 1
print(f"Found 0x{0x179229:08X} at offsets: {[f'0x{h:06X}' for h in hits]}")

# Also search for a nearby round number like 0x179200
target2 = struct.pack('<I', 0x179200)
hits2 = []
off = 0
while off < len(exe):
    idx = exe.find(target2, off)
    if idx == -1:
        break
    hits2.append(idx)
    off = idx + 1
print(f"Found 0x{0x179200:08X} at offsets: {[f'0x{h:06X}' for h in hits2]}")
