#!/usr/bin/env python3
"""
Find pointers TO the game_settings config tables from code.
Also map the complete structure hierarchy.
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

# Key table start addresses
tables = {
    "VERSUS LIMIT values": 0x0FF700,
    "GS P1 values (OFF/ON block 1)": 0x0FF754,
    "GS P1 values (OFF/ON block 2)": 0x0FF778,
    "GS P1 values (OFF/ON block 3)": 0x0FF79C,
    "GAME SETTINGS PAGE 1 items": 0x0FF7C0,
    "GS P2 values (OFF/ON flash)": 0x0FF854,
    "GS P2 values (OFF/ON vs mode)": 0x0FF878,
    "GS P2 values (BGM 0-3)": 0x0FF89C,
    "GS P2 values (SE 0-3)": 0x0FF8E0,
    "BUTTON SETTINGS page": 0x0FF924,
    "Button A values": 0x0FF998,
    "Button B values": 0x0FF9EC,
    "Button C values": 0x0FFA40,
    "Button D values": 0x0FFA94,
    "Button E values": 0x0FFAE8,
    "TIME RELEASE SETTINGS page": 0x0FFB3C,
    "RELEASE TYPE values": 0x0FFB80,
    "RELEASE CHARA pages (progressive)": 0x0FFBE4,
    "GS PAGE 2 items": None,  # need to find 
}

# Search for SH4 pointers to these table offsets
print("=== Finding code/data references to config tables ===\n")

for name, file_off in sorted(tables.items(), key=lambda x: x[1] if x[1] else 0):
    if file_off is None:
        continue
    sh4 = file_to_sh4(file_off)
    target_bytes = struct.pack('<I', sh4)
    
    refs = []
    pos = 0
    while True:
        idx = exe.find(target_bytes, pos)
        if idx == -1:
            break
        if idx != file_off:  # don't self-reference
            refs.append(idx)
        pos = idx + 1
    
    if refs:
        ref_str = ', '.join(f'0x{r:06X}' for r in refs[:5])
        print(f"  {name:35s}  0x{file_off:06X}  SH4=0x{sh4:08X}  refs: {ref_str}")
    else:
        print(f"  {name:35s}  0x{file_off:06X}  SH4=0x{sh4:08X}  NO REFS")

# Now find where GAME SETTINGS P2 page starts
# P2 title is 'GAME SETTINGS ' at 0x0FFD60, page header with RGBA (0,192,0)
# The P1 page header is at 0x0FF7C0: items=2 pad=0x10 (0,192,0) r=1 c=4 "GAME SETTINGS "
# P2 would be similar but with the P2 items

# Actually, let me search for all references to the "GAME SETTINGS " string
gs_str_sh4 = file_to_sh4(0x0FFD60)
print(f"\n=== References to 'GAME SETTINGS ' (SH4=0x{gs_str_sh4:08X}) ===")
target = struct.pack('<I', gs_str_sh4)
pos = 0
while True:
    idx = exe.find(target, pos)
    if idx == -1:
        break
    # Show context
    ctx = exe[max(0, idx-16):idx+16]
    hex_ctx = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  at 0x{idx:06X}: ...{hex_ctx}...")
    pos = idx + 1

# Search for the P2 page header similarly
# P2 should have different items: FLASH, VS MODE, BGM VOLUME, SE VOLUME, etc.
# Let's find where code actually selects between P1 and P2
# Look for reference to the P1 page header at 0x0FF7C0
p1_sh4 = file_to_sh4(0x0FF7C0)
p1_bytes = struct.pack('<I', p1_sh4)
print(f"\n=== References to P1 page header (SH4=0x{p1_sh4:08X}) ===")
pos = 0
while True:
    idx = exe.find(p1_bytes, pos)
    if idx == -1:
        break
    if idx != 0x0FF7C0:
        ctx_before = exe[max(0,idx-8):idx]
        ctx_after = exe[idx:idx+16]
        hex_before = ' '.join(f'{b:02X}' for b in ctx_before)
        hex_after = ' '.join(f'{b:02X}' for b in ctx_after)
        print(f"  at 0x{idx:06X}: {hex_before} | {hex_after}")
    pos = idx + 1

# Now let's find where GS P2 page header might be
# The P2 page has these items: >NEXT PAGE, FLASH, VS MODE, BGM VOLUME, SE VOLUME,
# BUTTON SETTINGS, RETURN TO FACTORY SETTINGS, SAVE&EXIT = 8 items
# It should also have header: items_count, 0x10, rgba(0,192,0), r=1, c=4, str_ptr GAME SETTINGS

# Let's search for the P2 items. P2 has '9' items and different value tables.
# Actually, looking at the parsed output:
# 0x0FF854: [PAGE HEADER] items=9 pad=0x8 (192,192,192) r=8 c=22 [OFF]
# This is items=9 -- but it doesn't have green title. It's the value-list for FLASH option.
# The actual P2 page header would reference the 'GAME SETTINGS ' title string.

# Let me look for all PAGE HEADER structures by scanning for the pattern:
# small_count < 0x20, pad (0x08 or 0x10), then 0xFF alpha
print(f"\n=== All page headers in wider range 0x0FF700-0x105000 ===")
for off in range(0x0FF700, 0x105000, 4):
    count = read_u32(off)
    if count < 1 or count > 0x20:
        continue
    if off + 8 >= len(exe):
        continue
    pad = read_u32(off + 4)
    if pad not in (0x08, 0x10):
        continue
    if off + 12 >= len(exe):
        continue
    rgba = read_u32(off + 8)
    alpha = (rgba >> 24) & 0xFF
    if alpha != 0xFF:
        continue
    if off + 20 > len(exe):
        continue
    row = struct.unpack_from('<H', exe, off + 12)[0]
    col = struct.unpack_from('<H', exe, off + 14)[0]
    ptr = read_u32(off + 16)
    if (ptr >> 24) != 0x8C:
        continue
    str_off = sh4_to_file(ptr)
    if str_off < 0 or str_off >= len(exe):
        continue
    if exe[str_off] < 0x20 or exe[str_off] >= 0x7F:
        continue
    s = read_string(str_off, 32)
    r = rgba & 0xFF
    g = (rgba >> 8) & 0xFF
    b = (rgba >> 16) & 0xFF
    
    kind = "TITLE" if pad == 0x10 else "VALUES"
    color = f"({r},{g},{b})"
    print(f"  0x{off:06X}: [{kind:6s}] n={count:2d} {color:14s} r={row:2d} c={col:2d}  [{s}]")
