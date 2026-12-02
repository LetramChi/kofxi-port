#!/usr/bin/env python3
"""Analyze the descriptor/linkage table for GAME SETTINGS menus."""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def sh4_to_file(a): return a - BASE
def f2s(o): return o + BASE
def read_u32(off): return struct.unpack_from('<I', exe, off)[0]

def read_string(off, max_len=48):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

# Decode the descriptor table 0x04BEE0-0x04C000
print('=== GS Descriptor 0x04BEE0-0x04C000 ===')
for off in range(0x04BEE0, 0x04C000, 4):
    v = read_u32(off)
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 <= fo < len(exe):
            desc = ''
            if 0x0FF400 <= fo <= 0x100100:
                tv = read_u32(fo)
                if tv == 0x10:
                    desc = '[PAGE_TITLE]'
                elif tv == 0x08:
                    desc = '[ITEM recsize=8]'
                elif tv <= 20:
                    desc = f'[count={tv}]'
                elif (tv >> 24) == 0xFF:
                    desc = '[RGBA]'
            elif fo < 0x0FF400:
                desc = '[CODE]'
            elif fo > 0x100100:
                tv = read_u32(fo)
                desc = f'[data=0x{tv:08X}]'
            print(f'  0x{off:06X}: -> 0x{fo:06X}  {desc}')
        else:
            print(f'  0x{off:06X}: -> OOB')
    else:
        print(f'  0x{off:06X}: 0x{v:08X}  ({v})')

# Now let's trace the P1 page structure correctly
print('\n\n=== GS P1 Page structure at 0x0FF574 ===')
off = 0x0FF574
# Title record: [recsize=0x10] [RGBA green] [row,col] [str_ptr]
recsize = read_u32(off)
rgba = read_u32(off+4)
row = struct.unpack_from('<H', exe, off+8)[0]
col = struct.unpack_from('<H', exe, off+10)[0]
ptr = read_u32(off+12)
s = read_string(sh4_to_file(ptr))
print(f'  TITLE at 0x{off:06X}: recsize=0x{recsize:X} row={row} col={col} [{s}]')
off += 16

# Items: each [recsize=0x08] [RGBA gray] [row,col] [str_ptr]
item_idx = 0
while True:
    recsize = read_u32(off)
    if recsize != 0x08:
        print(f'  --- End of items at 0x{off:06X} (next u32 = {recsize}, not 0x08) ---')
        break
    rgba = read_u32(off+4)
    row = struct.unpack_from('<H', exe, off+8)[0]
    col = struct.unpack_from('<H', exe, off+10)[0]
    ptr = read_u32(off+12)
    s = read_string(sh4_to_file(ptr))
    print(f'  item[{item_idx:2d}] at 0x{off:06X}: row={row:2d} col={col:2d} [{s}]')
    off += 16
    item_idx += 1

# Now parse value lists
# At off we should have value list for item 0 (>NEXT PAGE) - probably none
# Item 0 = >NEXT PAGE transitions to P2, probably no value list
# Item 1 = PLAY TIME
print(f'\n  Value lists starting at 0x{off:06X}:')
value_items = ['>NEXT PAGE', 'PLAY TIME', 'HOW TO PLAY', 'DIFFICULTY', 
               'VERSUS LIMIT', 'CONTINUE', 'CONT.SERVICE', 'BLOOD', 'SAVE&EXIT']

# The value list for PLAY TIME starts at 0x0FF614 = count=10
# So between 0x0FF614 and the last item... let me parse each value list

i = 0
while off < 0x0FF920:
    count = read_u32(off)
    if count > 20 or count == 0:
        print(f'  Bad count {count} at 0x{off:06X}, stopping')
        break
    
    # Next should be first value record
    first_recsize = read_u32(off + 4)
    if first_recsize != 0x08:
        print(f'  Expected recsize=0x08 at 0x{off+4:06X}, got 0x{first_recsize:X}')
        break
    
    print(f'\n  Value list [{i}] at 0x{off:06X}: count={count}')
    off += 4  # skip count
    
    for j in range(count):
        recsize = read_u32(off)
        rgba = read_u32(off+4)
        row = struct.unpack_from('<H', exe, off+8)[0]
        col = struct.unpack_from('<H', exe, off+10)[0]
        ptr = read_u32(off+12)
        if (ptr >> 24) == 0x8C:
            s = read_string(sh4_to_file(ptr))
        else:
            s = f'ptr=0x{ptr:08X}'
        print(f'    [{j}] 0x{off:06X}: rec=0x{recsize:X} row={row:2d} col={col:2d} [{s}]')
        off += 16
    
    i += 1

# Now the P2 page
print(f'\n\n=== GS P2 Page structure at 0x{off:06X} ===')
recsize = read_u32(off)
print(f'  recsize = 0x{recsize:X}')
if recsize == 0x10:
    rgba = read_u32(off+4)
    row = struct.unpack_from('<H', exe, off+8)[0]
    col = struct.unpack_from('<H', exe, off+10)[0]
    ptr = read_u32(off+12)
    s = read_string(sh4_to_file(ptr))
    print(f'  TITLE at 0x{off:06X}: row={row} col={col} [{s}]')
    off += 16
    
    item_idx = 0
    while True:
        recsize = read_u32(off)
        if recsize != 0x08:
            print(f'  --- End of items at 0x{off:06X} (next u32 = {recsize}) ---')
            break
        rgba = read_u32(off+4)
        row = struct.unpack_from('<H', exe, off+8)[0]
        col = struct.unpack_from('<H', exe, off+10)[0]
        ptr = read_u32(off+12)
        s = read_string(sh4_to_file(ptr))
        print(f'  item[{item_idx:2d}] at 0x{off:06X}: row={row:2d} col={col:2d} [{s}]')
        off += 16
        item_idx += 1
    
    # P2 value lists
    print(f'\n  P2 Value lists starting at 0x{off:06X}:')
    i = 0
    while off < 0x0FFA00:
        count = read_u32(off)
        if count > 20 or count == 0:
            print(f'  End at 0x{off:06X} (val={count})')
            break
        
        print(f'\n  P2 Value list [{i}] at 0x{off:06X}: count={count}')
        off += 4
        
        for j in range(count):
            recsize = read_u32(off)
            rgba = read_u32(off+4)
            row = struct.unpack_from('<H', exe, off+8)[0]
            col = struct.unpack_from('<H', exe, off+10)[0]
            ptr = read_u32(off+12)
            if (ptr >> 24) == 0x8C:
                s = read_string(sh4_to_file(ptr))
            else:
                s = f'ptr=0x{ptr:08X}'
            print(f'    [{j}] 0x{off:06X}: row={row:2d} col={col:2d} [{s}]')
            off += 16
        
        i += 1
else:
    print(f'  Not a title, value = 0x{recsize:X}')

print(f'\n=== Continue from 0x{off:06X} (BUTTON SETTINGS?) ===')
recsize = read_u32(off)
if recsize == 0x10:
    rgba = read_u32(off+4)
    row = struct.unpack_from('<H', exe, off+8)[0]
    col = struct.unpack_from('<H', exe, off+10)[0]
    ptr = read_u32(off+12)
    s = read_string(sh4_to_file(ptr))
    print(f'  TITLE at 0x{off:06X}: row={row} col={col} [{s}]')
