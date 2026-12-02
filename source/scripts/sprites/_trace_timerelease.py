#!/usr/bin/env python3
"""Trace the TIME RELEASE data structures and find what controls character unlock."""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def sh4_to_file(a): return a - BASE
def file_to_sh4(o): return o + BASE
def read_u32(off): return struct.unpack_from('<I', exe, off)[0]
def read_u16(off): return struct.unpack_from('<H', exe, off)[0]
def read_u8(off): return exe[off]

def read_string(off, max_len=48):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')


# ============================================================
# 1. Parse TIME RELEASE value structures at 0x0FFB80+
# ============================================================
print("=== TIME RELEASE value area 0x0FFB80+ ===")
off = 0x0FFB80
count = read_u32(off)
print(f"  Count header at 0x{off:06X}: count={count}")
off += 4

for i in range(count if count < 20 else 6):
    recsize = read_u32(off)
    if recsize != 0x08:
        print(f"  [Unexpected recsize=0x{recsize:X} at 0x{off:06X}]")
        # Show raw
        print(f"    raw: {exe[off:off+16].hex()}")
        off += 16
        continue
    rgba = read_u32(off + 4)
    row = read_u16(off + 8)
    col = read_u16(off + 10)
    ptr = read_u32(off + 12)
    s = ""
    if (ptr >> 24) == 0x8C:
        fo = sh4_to_file(ptr)
        if 0 <= fo < len(exe):
            s = read_string(fo)
    print(f"  [{i}] 0x{off:06X}: row={row:2d} col={col:2d} [{s}]")
    off += 16

# Continue to see what follows
print(f"\n  After value list, at 0x{off:06X}:")
for j in range(8):
    v = read_u32(off + j*4)
    desc = ""
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 <= fo < len(exe):
            desc = f"-> file 0x{fo:06X}"
            fv = read_u32(fo)
            if fv == 0x10:
                desc += " [PAGE_TITLE]"
            elif fv == 0x08:
                p = read_u32(fo + 12)
                if (p >> 24) == 0x8C:
                    desc += f" [rec:{read_string(sh4_to_file(p))}]"
    print(f"  0x{off+j*4:06X}: 0x{v:08X}  {desc}")


# ============================================================
# 2. Parse the TIME RELEASE page structure
# ============================================================
print("\n\n=== TIME RELEASE page structure ===")
# Let's look for a title record with "TIME RELEASE SETTINGS"
# The string is at 0x0FFFA0. Let me search for a ptr to 0x8C10FEA0
# SH4 addr of 0x0FFFA0 = 0x8C10FEA0
target_sh4 = file_to_sh4(0x0FFFA0)
print(f"  Looking for SH4 ptr 0x{target_sh4:08X} to 'TIME RELEASE SETTINGS'")

# Search for this pointer in the executable
target_bytes = struct.pack('<I', target_sh4)
pos = 0
found = []
while True:
    pos = exe.find(target_bytes, pos)
    if pos == -1:
        break
    found.append(pos)
    pos += 1

print(f"  Found at offsets: {[f'0x{f:06X}' for f in found]}")

for f in found:
    # Check if this is part of a title record (preceded by 0x10 RGBA row col)
    if f >= 12:
        recsize = read_u32(f - 12)
        if recsize == 0x10:
            print(f"  -> PAGE TITLE at 0x{f-12:06X}")
            rgba = read_u32(f - 8)
            row = read_u16(f - 4)
            col = read_u16(f - 2)
            print(f"     RGBA=0x{rgba:08X} row={row} col={col}")
            
            # Parse items after title
            off = f + 4  # after the str_ptr
            item_idx = 0
            while True:
                rs = read_u32(off)
                if rs != 0x08:
                    print(f"     End of items at 0x{off:06X} (val={rs})")
                    break
                rgba = read_u32(off + 4)
                row = read_u16(off + 8)
                col = read_u16(off + 10)
                ptr = read_u32(off + 12)
                s = ""
                if (ptr >> 24) == 0x8C:
                    fo = sh4_to_file(ptr)
                    if 0 <= fo < len(exe):
                        s = read_string(fo)
                print(f"     item[{item_idx}] 0x{off:06X}: row={row:2d} col={col:2d} [{s}]")
                off += 16
                item_idx += 1
                if item_idx > 20:
                    break


# ============================================================
# 3. Descriptor table continuation after GS P2 (0x04BF78+)
# ============================================================
print("\n\n=== Descriptor table 0x04BF78 - 0x04C080 ===")
for off in range(0x04BF78, 0x04C080, 4):
    v = read_u32(off)
    desc = ""
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        if 0 <= fo < len(exe):
            fv = read_u32(fo)
            if fv == 0x10:
                desc = "[PAGE_TITLE]"
            elif fv == 0x08:
                p = read_u32(fo + 12)
                if (p >> 24) == 0x8C:
                    desc = f"[rec:{read_string(sh4_to_file(p))}]"
            elif 0 < fv <= 30:
                desc = f"[count={fv}]"
            elif fo >= 0x170000:
                desc = "[SRAM]"
            elif fo >= 0x100000:
                # Could be a data/code reference
                desc = f"[data=0x{fv:08X}]"
            else:
                desc = f"[data=0x{fv:08X}]"
        print(f"  0x{off:06X}: 0x{v:08X} -> 0x{fo:06X}  {desc}")
    else:
        print(f"  0x{off:06X}: 0x{v:08X}  (literal={v})")


# ============================================================
# 4. Look at the GAME SETTINGS P2 hidden TIME RELEASE entry
# ============================================================
print("\n\n=== Searching for TIME RELEASE in GS P2 descriptor ===")
# The TIME RELEASE is HIDDEN in GAME SETTINGS P2.
# Let's check if there's a descriptor entry pointing to the 
# TIME RELEASE page (0x0FFB24 or similar) and an SRAM address.

# Actually, let me look at the raw hex around 0x04BD18 where 
# the global pointers are stored
print("\n=== Global descriptor pointers 0x04BD18 ===")
for off in range(0x04BD18, 0x04BD40, 4):
    v = read_u32(off)
    if (v >> 24) == 0x8C:
        fo = sh4_to_file(v)
        fv = read_u32(fo) if 0 <= fo < len(exe) else 0
        desc = ""
        if 0 < fv <= 30:
            desc = f"count={fv}"
        elif fv == 0x10:
            desc = "PAGE_TITLE"
        elif fv == 0x08:
            p = read_u32(fo + 12)
            if (p >> 24) == 0x8C:
                desc = f"rec:{read_string(sh4_to_file(p))}"
        print(f"  0x{off:06X}: -> 0x{fo:06X} ({desc})")
    else:
        print(f"  0x{off:06X}: 0x{v:08X}")


# ============================================================
# 5. Look at save file diff area for TIME RELEASE
# (the saves we compared previously)
# ============================================================
print("\n\n=== Checking save files for TIME RELEASE data ===")
import os
saves = []
for name in ['save_locked.nvmem', 'save_unlocked.nvmem']:
    path = os.path.join('rom_samples', name)
    if not os.path.exists(path):
        path = name
    if os.path.exists(path):
        with open(path, 'rb') as f:
            saves.append((name, f.read()))
        print(f"  Loaded {name}: {len(saves[-1][1])} bytes")
    else:
        print(f"  NOT FOUND: {name}")

if len(saves) == 2:
    locked = saves[0][1]
    unlocked = saves[1][1]
    # Show diff in the 0x0060-0x0080 region (where char flags were)
    print("\n  Save diff region 0x0060-0x0090:")
    for off in range(0x0060, 0x0090):
        l = locked[off]
        u = unlocked[off]
        if l != u:
            print(f"    0x{off:04X}: locked=0x{l:02X} unlocked=0x{u:02X}")

# ============================================================
# 6. Search for SRAM addresses near the TIME RELEASE 
# ============================================================
print("\n\n=== TIME RELEASE value records at 0x0FFB84 ===")
# 0x0FFB80 has count=4, then value records should follow
off = 0x0FFB84
for i in range(10):
    raw = exe[off:off+16]
    vals = struct.unpack_from('<IIII', raw)
    s = ""
    if (vals[3] >> 24) == 0x8C:
        fo = sh4_to_file(vals[3])
        if 0 <= fo < len(exe):
            s = read_string(fo)
    print(f"  0x{off:06X}: {vals[0]:08X} {vals[1]:08X} {vals[2]:04X},{(vals[2]>>16):04X} ptr=0x{vals[3]:08X} [{s}]")
    off += 16

# ============================================================
# 7. Hex dump TIME RELEASE area 0x0FFB24-0x0FFC80
# ============================================================
print("\n\n=== Hex dump 0x0FFB24-0x0FFC80 ===")
for row in range(0x0FFB24, 0x0FFC80, 16):
    hexstr = " ".join(f"{exe[row+i]:02X}" for i in range(16) if row+i < len(exe))
    asciistr = "".join(chr(exe[row+i]) if 32 <= exe[row+i] < 127 else "." for i in range(16) if row+i < len(exe))
    print(f"  0x{row:06X}: {hexstr:47s}  {asciistr}")
