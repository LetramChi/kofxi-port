#!/usr/bin/env python3
"""
Analyze save files and search for SRAM init data in the executable.
Goal: find where character unlock flags live and how to patch them.
"""
import struct
import sys

SAVES_DIR = 'rom_samples/saves'
EXE_ORIGINAL = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'

with open(f'{SAVES_DIR}/save_locked.nvmem', 'rb') as f:
    locked = f.read()
with open(f'{SAVES_DIR}/save_unlocked.nvmem', 'rb') as f:
    unlocked = f.read()
with open(EXE_ORIGINAL, 'rb') as f:
    exe = f.read()

print(f"=== Files loaded ===")
print(f"  locked:   {len(locked)} bytes")
print(f"  unlocked: {len(unlocked)} bytes")
print(f"  exe:      {len(exe)} bytes")

# ---------------------------------------------------------------
# 1. Detailed save structure analysis
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== SAVE STRUCTURE ANALYSIS ===")
print(f"{'='*70}")

# Find all ASCII strings in the save
print(f"\n--- ASCII strings in locked save ---")
in_str = False
str_start = 0
for i in range(len(locked)):
    if 32 <= locked[i] < 127:
        if not in_str:
            str_start = i
            in_str = True
    else:
        if in_str and (i - str_start) >= 4:
            s = locked[str_start:i].decode('ascii', errors='replace')
            print(f"  0x{str_start:04X}: {s!r}")
        in_str = False

# Find the magic number 67452301
print(f"\n--- Magic number 67 45 23 01 in save ---")
magic = b'\x67\x45\x23\x01'
pos = 0
while True:
    pos = locked.find(magic, pos)
    if pos < 0:
        break
    print(f"  0x{pos:04X}")
    pos += 1

# Search for this magic in the exe
print(f"\n--- Magic number 67 45 23 01 in executable ---")
pos = 0
while True:
    pos = exe.find(magic, pos)
    if pos < 0:
        break
    # Show context
    ctx = exe[pos:pos+32]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  0x{pos:06X}: {hex_s}")
    pos += 1

# ---------------------------------------------------------------
# 2. Focus on the unlock flags region (0x0068-0x0072)
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== CHARACTER UNLOCK FLAGS (save offset 0x0060-0x0080) ===")
print(f"{'='*70}")

for name, data in [("LOCKED", locked), ("UNLOCKED", unlocked)]:
    print(f"\n  {name}:")
    for off in range(0x0060, 0x0080, 16):
        chunk = data[off:off+16]
        hex_s = ' '.join(f'{b:02X}' for b in chunk)
        print(f"    0x{off:04X}: {hex_s}")

print(f"\n  Individual flag bytes (0x0068 to 0x0072):")
for off in range(0x0068, 0x0073):
    lv = locked[off]
    uv = unlocked[off]
    marker = " <-- CHANGED" if lv != uv else ""
    print(f"    0x{off:04X}: locked={lv} unlocked={uv}{marker}")

# Map to character names (from time_release + debug_ext menus)
# Time Release: ADELHIDE, GAI, SILBER, JAZU, HAYATE, ?
# Debug: PS GAI, PS HAYATE, PS ADELHIDE, PS SILBER, PS JAZU, PS SHION, PS MAGAKI, PS SAME
chars_tr = ["ADELHIDE", "GAI", "SILBER", "JAZU", "HAYATE", "?"]
print(f"\n  Time Release characters: {chars_tr}")
print(f"  Debug PS characters: GAI, HAYATE, ADELHIDE, SILBER, JAZU, SHION, MAGAKI, SAME")

# ---------------------------------------------------------------
# 3. Analyze the 0x02C0-0x0340 region (value 1->2 changes) 
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== REGION 0x02C0-0x0340 (flags that go 1->2) ===")
print(f"{'='*70}")

for off in range(0x02C0, 0x0340, 16):
    l_chunk = locked[off:off+16]
    u_chunk = unlocked[off:off+16]
    l_hex = ' '.join(f'{b:02X}' for b in l_chunk)
    u_hex = ' '.join(f'{b:02X}' for b in u_chunk)
    any_diff = any(l_chunk[i] != u_chunk[i] for i in range(min(16, len(l_chunk))))
    if any_diff:
        print(f"  LOCK 0x{off:04X}: {l_hex}")
        print(f"  UNLK 0x{off:04X}: {u_hex}")
    else:
        print(f"       0x{off:04X}: {l_hex}")

# Count how many 1->2 changes
inc_count = 0
for off in range(0x02C0, 0x0340):
    if locked[off] == 1 and unlocked[off] == 2:
        inc_count += 1
        print(f"  0x{off:04X}: 1→2")
print(f"\n  Total 1→2 changes in 0x02C0-0x0340: {inc_count}")

# ---------------------------------------------------------------
# 4. SXA_MVSPINFO structures analysis
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== SXA_MVSPINFO STRUCTURES ===")
print(f"{'='*70}")

sxa_tag = b'SXA_MVSPINFO'
pos = 0
while True:
    pos = locked.find(sxa_tag, pos)
    if pos < 0:
        break
    print(f"\n  Header at 0x{pos:04X}")
    # Dump surrounding context (32 bytes before, 64 after)
    dump_start = max(0, pos - 64)
    for off in range(dump_start, min(len(locked), pos + 64), 16):
        l_chunk = locked[off:off+16]
        u_chunk = unlocked[off:off+16]
        l_hex = ' '.join(f'{b:02X}' for b in l_chunk)
        u_hex = ' '.join(f'{b:02X}' for b in u_chunk)
        l_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in l_chunk)
        any_diff = any(l_chunk[i] != u_chunk[i] for i in range(min(16, len(l_chunk))))
        if any_diff:
            print(f"    LOCK 0x{off:04X}: {l_hex}  {l_asc}")
            u_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in u_chunk)
            print(f"    UNLK 0x{off:04X}: {u_hex}  {u_asc}")
        else:
            print(f"         0x{off:04X}: {l_hex}  {l_asc}")
    pos += 1

# Also search for SXA_ strings in the EXE
print(f"\n--- SXA_ strings in executable ---")
sxa_gen = b'SXA_'
pos = 0
while True:
    pos = exe.find(sxa_gen, pos)
    if pos < 0:
        break
    end = pos
    while end < len(exe) and end < pos + 64 and exe[end] != 0:
        end += 1
    s = exe[pos:end].decode('ascii', errors='replace')
    print(f"  0x{pos:06X}: {s!r}")
    pos += 1

# ---------------------------------------------------------------
# 5. Search executable for SRAM init patterns
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== SEARCH EXE FOR SRAM INIT PATTERNS ===")
print(f"{'='*70}")

# Search for the locked save's unlock flags pattern: 02 00 00 02 01 02 01 00 01 00 01
unlock_pattern_locked = bytes([0x02, 0x00, 0x00, 0x02, 0x01, 0x02, 0x01, 0x00, 0x01, 0x00, 0x01])
print(f"\n--- Searching for locked unlock pattern (02 00 00 02 01 02 01 00 01 00 01) ---")
pos = 0
while True:
    pos = exe.find(unlock_pattern_locked, pos)
    if pos < 0:
        break
    ctx_start = max(0, pos - 16)
    ctx_end = min(len(exe), pos + len(unlock_pattern_locked) + 16)
    ctx = exe[ctx_start:ctx_end]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  EXE 0x{pos:06X} (context from 0x{ctx_start:06X}): {hex_s}")
    pos += 1

# Also try subsets of the pattern
print(f"\n--- Searching for shorter patterns ---")
for subpat_name, subpat in [
    ("02 00 00 02 01 02 01", bytes([0x02, 0x00, 0x00, 0x02, 0x01, 0x02, 0x01])),
    ("01 02 01 00 01 00 01", bytes([0x01, 0x02, 0x01, 0x00, 0x01, 0x00, 0x01])),
]:
    pos = 0
    matches = []
    while True:
        pos = exe.find(subpat, pos)
        if pos < 0:
            break
        matches.append(pos)
        pos += 1
    print(f"  Pattern '{subpat_name}': {len(matches)} matches")
    for m in matches[:5]:
        ctx_start = max(0, m - 8)
        ctx = exe[ctx_start:m+len(subpat)+8]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f"    0x{m:06X}: {hex_s}")

# Search for the F0 F0 F0 F0 pattern (the value at 0x0026-0x0029 in locked)
print(f"\n--- Searching for F0 F0 F0 F0 in exe ---")
f0_pat = b'\xF0\xF0\xF0\xF0'
pos = 0
matches = []
while True:
    pos = exe.find(f0_pat, pos)
    if pos < 0:
        break
    matches.append(pos)
    pos += 1
print(f"  Found {len(matches)} matches")
for m in matches[:10]:
    ctx = exe[max(0, m-8):m+12]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"    0x{m:06X}: {hex_s}")

# ---------------------------------------------------------------
# 6. Search for the save header pattern (67452301 F8 00)
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== SEARCH EXE FOR SAVE HEADER COPY ===")
print(f"{'='*70}")

# The locked save starts at 0x0020 with: 67 45 23 01 F8 00
save_header = bytes([0x67, 0x45, 0x23, 0x01, 0xF8, 0x00])
pos = 0
while True:
    pos = exe.find(save_header, pos)
    if pos < 0:
        break
    ctx = exe[pos:min(len(exe), pos+48)]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in ctx)
    print(f"  0x{pos:06X}: {hex_s}")
    print(f"           {asc}")
    pos += 1

# ---------------------------------------------------------------
# 7. Time Release region in save (0x2020-0x2040) 
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== TIME RELEASE / GAME SETTINGS IN SAVE (0x2010-0x2050) ===")
print(f"{'='*70}")

for off in range(0x2010, 0x2050, 16):
    l_chunk = locked[off:off+16]
    u_chunk = unlocked[off:off+16]
    l_hex = ' '.join(f'{b:02X}' for b in l_chunk)
    u_hex = ' '.join(f'{b:02X}' for b in u_chunk)
    any_diff = any(l_chunk[i] != u_chunk[i] for i in range(min(16, len(l_chunk))))
    if any_diff:
        print(f"  LOCK 0x{off:04X}: {l_hex}")
        print(f"  UNLK 0x{off:04X}: {u_hex}")
    else:
        print(f"       0x{off:04X}: {l_hex}")

# Search for the locked game settings pattern in exe
gs_pattern = locked[0x2020:0x202C]
print(f"\n--- Searching exe for locked game settings pattern ---")
print(f"  Pattern: {' '.join(f'{b:02X}' for b in gs_pattern)}")
pos = 0
while True:
    pos = exe.find(gs_pattern, pos)
    if pos < 0:
        break
    ctx = exe[max(0, pos-16):pos+32]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  0x{pos:06X}: {hex_s}")
    pos += 1

# ---------------------------------------------------------------
# 8. Look for SH-4 addresses referencing SRAM
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== SH-4 SRAM REFERENCES IN EXE ===")
print(f"{'='*70}")

# Atomiswave SRAM is at 0x00200000 in physical address space
# Through SH-4 P1/P2 mapping:
#   0x80200000 (cached)
#   0xA0200000 (uncached)
#
# But could also be at a custom location. Let's check for common SRAM addresses.
sram_addrs = [
    (0x80200000, "P1 cached SRAM"),
    (0xA0200000, "P2 uncached SRAM"),
    (0x00200000, "Physical SRAM"),
]

for addr, desc in sram_addrs:
    # Search for this address as little-endian u32 in the executable
    pat = struct.pack('<I', addr)
    pos = 0
    matches = []
    while True:
        pos = exe.find(pat, pos)
        if pos < 0:
            break
        matches.append(pos)
        pos += 1
    print(f"  0x{addr:08X} ({desc}): {len(matches)} refs")
    for m in matches[:5]:
        ctx = exe[max(0, m-4):m+8]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f"    0x{m:06X}: {hex_s}")

# Also check for 0x8C000000+0x200000 = 0x8C200000
for base in [0x8C000000, 0xAC000000]:
    addr = base + 0x200000
    pat = struct.pack('<I', addr)
    pos = 0
    matches = []
    while True:
        pos = exe.find(pat, pos)
        if pos < 0:
            break
        matches.append(pos)
        pos += 1
    print(f"  0x{addr:08X} (base+0x200000): {len(matches)} refs")
    for m in matches[:5]:
        ctx = exe[max(0, m-4):m+8]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f"    0x{m:06X}: {hex_s}")

# ---------------------------------------------------------------
# 9. Search for SRAM init table - look for the full initial data block
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== SEARCH FOR SRAM INIT DATA BLOCK ===")
print(f"{'='*70}")

# The first save has repeating structure. The first two blocks start with:
# 67 45 23 01 F8 00 ...
# Let's search for the pattern at the start of the save (0x0020-0x0030)
init_block = locked[0x0020:0x0030]
print(f"  Init block (0x0020-0x002F): {' '.join(f'{b:02X}' for b in init_block)}")
pos = 0
while True:
    pos = exe.find(init_block, pos)
    if pos < 0:
        break
    # Show wider context
    ctx = exe[pos:min(len(exe), pos+64)]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  0x{pos:06X}: {hex_s}")
    pos += 1

# Try without the F0F0F0F0 (which might be runtime-generated)
init_block2 = locked[0x0020:0x0026]  # Just 67 45 23 01 F8 00
print(f"\n  Init block short (0x0020-0x0025): {' '.join(f'{b:02X}' for b in init_block2)}")
# Already searched above as save_header

# ---------------------------------------------------------------
# 10. Look at the backup (0x0080) copy vs primary (0x0020)
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== PRIMARY vs BACKUP BLOCK in locked save ===")
print(f"{'='*70}")

print(f"\n  Primary block (0x0020-0x007F):")
for off in range(0x0020, 0x0080, 16):
    chunk = locked[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f"    0x{off:04X}: {hex_s}  {asc}")

print(f"\n  Backup block (0x0080-0x00DF):")
for off in range(0x0080, 0x00E0, 16):
    chunk = locked[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f"    0x{off:04X}: {hex_s}  {asc}")

# Compare primary and backup
print(f"\n  Differences between primary and backup:")
for i in range(0x60):
    pv = locked[0x0020 + i]
    bv = locked[0x0080 + i]
    if pv != bv:
        print(f"    offset+{i:02X}: primary={pv:02X} backup={bv:02X}")

# ---------------------------------------------------------------
# 11. Full non-zero region scan of save 
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== ALL NON-ZERO REGIONS IN LOCKED SAVE ===")
print(f"{'='*70}")

in_region = False
region_start = 0
for i in range(len(locked)):
    if locked[i] != 0:
        if not in_region:
            region_start = i
            in_region = True
    else:
        if in_region:
            size = i - region_start
            if size >= 4:  # Only show regions >= 4 bytes
                print(f"  0x{region_start:04X}-0x{i-1:04X} ({size} bytes)")
            in_region = False

# ---------------------------------------------------------------
# 12. Deep search: look for code that writes the init values
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== SEARCH FOR CODE PATTERNS (SH-4 MOV instructions) ===")
print(f"{'='*70}")

# In SH-4, immediate values are loaded with MOV #imm, Rn (0xE_nn)
# Look for code that loads the values 0x67, 0x45, 0x23, 0x01 (the magic)
# Also look for MOV.L @(disp, PC), Rn that references the magic

# Actually, the most effective approach is to look for the SXA strings
# in the exe since they must be written to SRAM
print(f"\n  Looking for save-related strings in exe...")
for search_str in [b'SXA_TOTAL_TIME', b'SXA_MVSPINFO', b'SXA_']:
    pos = 0
    while True:
        pos = exe.find(search_str, pos)
        if pos < 0:
            break
        end = pos
        while end < len(exe) and end < pos + 64 and exe[end] != 0:
            end += 1
        s = exe[pos:end].decode('ascii', errors='replace')
        # Show context around (including before to find struct layout)
        ctx_start = max(0, pos - 32)
        ctx = exe[ctx_start:pos+48]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f"  0x{pos:06X}: {s!r}")
        print(f"    Context from 0x{ctx_start:06X}: {hex_s}")
        pos += 1

# ---------------------------------------------------------------
# 13. Check if save structure offsets map to specific regions in exe
# ---------------------------------------------------------------
print(f"\n{'='*70}")
print(f"=== MAPPING SAVE OFFSETS TO EXE DATA ===")
print(f"{'='*70}")

# The game settings in save at 0x2020 has specific values
# Let's look at what the game settings P1 defaults are in the exe
# and compare with the save
print(f"\n  Save game settings area (0x2018-0x2044):")
for name, data in [("LOCKED  ", locked), ("UNLOCKED", unlocked)]:
    hex_s = ' '.join(f'{b:02X}' for b in data[0x2018:0x2044])
    print(f"    {name}: {hex_s}")

# The save structure likely has:
# 0x2020: game settings values (difficulty, time, etc.)
# These correspond to the game_settings_p1 options

# Let's look at the full 0x2000-0x2050 region
print(f"\n  Full game region (0x2000-0x2050):")
for name, data in [("LOCKED", locked), ("UNLOCKED", unlocked)]:
    print(f"\n    {name}:")
    for off in range(0x2000, 0x2050, 16):
        chunk = data[off:off+16]
        hex_s = ' '.join(f'{b:02X}' for b in chunk)
        print(f"      0x{off:04X}: {hex_s}")
