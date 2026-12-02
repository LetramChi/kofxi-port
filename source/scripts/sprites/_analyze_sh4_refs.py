#!/usr/bin/env python3
"""Search for SH-4 address references to SXA structures in the executable."""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'

with open(EXE, 'rb') as f:
    exe = f.read()

# Read header
print('=== Header ===')
for name, off in [('load_off', 0x60), ('game_pc', 0x64), ('prog_size', 0x68), ('test_pc', 0x6C)]:
    val = struct.unpack_from('<I', exe, off)[0]
    print(f'  {name} = 0x{val:08X}')

game_pc = struct.unpack_from('<I', exe, 0x64)[0]
test_pc = struct.unpack_from('<I', exe, 0x6C)[0]
print(f'\n  game_pc physical = 0x{game_pc & 0x1FFFFFFF:08X}')
print(f'  test_pc physical = 0x{test_pc & 0x1FFFFFFF:08X}')

# Mapping: SH4_addr = 0x8C000000 + file_offset
BASE = 0x8C000000

# Search for SH-4 address references to SXA strings
sxa_refs = {
    'SXA_MVSPTIME': 0x1053E8,
    'SXA_MVSPINFO': 0x1053F8,
    'SXA_CREDIT': 0x122860,
    'SXA_TOTAL_TIME': 0x12286B,
    'SXA_SYSTEM_SETTING': 0x12287A,
    'SXA_CREDIT_CONF': 0x12288D,
    'SXA_COIN_NUM': 0x12289D,
}

print(f'\n=== SXA string references in code ===')
for name, offset in sxa_refs.items():
    sh4_addr = BASE + offset
    pat = struct.pack('<I', sh4_addr)
    pos = 0
    matches = []
    while True:
        pos = exe.find(pat, pos)
        if pos < 0:
            break
        matches.append(pos)
        pos += 1
    print(f'\n  {name} (file=0x{offset:06X}, SH4=0x{sh4_addr:08X}): {len(matches)} refs')
    for m in matches:
        # Show surrounding context (this is a literal pool entry)
        ctx = exe[max(0, m-8):min(len(exe), m+12)]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f'    0x{m:06X}: {hex_s}')

# Search for SRAM base address references
print(f'\n=== SRAM address references ===')
for addr, desc in [(0x80200000, "P1-cached"), (0xA0200000, "P2-uncached")]:
    pat = struct.pack('<I', addr)
    pos = 0
    matches = []
    while True:
        pos = exe.find(pat, pos)
        if pos < 0:
            break
        matches.append(pos)
        pos += 1
    print(f'\n  0x{addr:08X} ({desc}): {len(matches)} refs')
    for m in matches:
        ctx = exe[max(0, m-8):min(len(exe), m+16)]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f'    0x{m:06X}: {hex_s}')

# Now let's look at the code around SRAM refs to find the SRAM init routine
# Focus on the 0xA0200000 (uncached) refs since those are used for init/writes
print(f'\n=== Detailed code around SRAM write refs ===')
addr = 0xA0200000
pat = struct.pack('<I', addr)
pos = 0
while True:
    pos = exe.find(pat, pos)
    if pos < 0:
        break
    # This is likely a literal pool entry. Dump wider context
    # to find the function that uses it
    dump_start = max(0, (pos - 128) & ~0x1)
    dump_end = min(len(exe), pos + 64)
    print(f'\n  --- SRAM ref at literal pool 0x{pos:06X} ---')
    for off in range(dump_start, dump_end, 16):
        chunk = exe[off:off+16]
        hex_s = ' '.join(f'{b:02X}' for b in chunk)
        asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
        marker = ' <<< SRAM ADDR' if off <= pos < off + 16 else ''
        print(f'    0x{off:06X}: {hex_s}  {asc}{marker}')
    pos += 1

# Look for debug PS flags in the save/exe relationship
print(f'\n=== Debug PS character flags ===')
# The debug settings at 0x100330-0x1003A0 have PS GAI, PS HAYATE, etc.
# These are u16 ON/OFF values. Let's see if there's a table of character IDs
# near the PS strings
for off in range(0x100330, 0x1003B0, 16):
    chunk = exe[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f'  0x{off:06X}: {hex_s}  {asc}')

# Search for the character string references near PS settings
# Time release chars are: ADELHIDE(0x100024), GAI(0x100030), SILBER(0x100034),
# JAZU(0x10003C), HAYATE(0x100044), ?(0x10004C)
print(f'\n=== Character string context ===')
for off in range(0x100018, 0x100058, 16):
    chunk = exe[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f'  0x{off:06X}: {hex_s}  {asc}')

# Now let's look for the actual character lock check
# In fighting games, the character select screen typically reads a table
# that says which characters are available. Let's look for patterns.

# The SXA_MVSPINFO structure in save has:
# +0x00: "SXA_MVSPINFO" (12 bytes)
# +0x0C: counter (02 locked, 04 unlocked)  
# +0x10: 01 01 01 01 (constant)
# +0x14: 4-byte CRC
# +0x18: value (06->03)
# +0x1C: timestamp (year LE, month, day)
# +0x20: value (01->02)
# +0x28: value (01->02)

# The counter at +0x0C goes from 02->04 when unlocked.
# Let's look for code that checks this counter value.

# Actually, let me take a different approach:
# Look at the region right after SXA_COIN_NUM string in the exe
# at 0x1228AA (end of SXA_COIN_NUM + null)
print(f'\n=== Data after SXA strings (0x1228A0-0x122940) ===')
for off in range(0x1228A0, 0x122940, 16):
    chunk = exe[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f'  0x{off:06X}: {hex_s}  {asc}')

# The SXA_MVSPINFO string in the exe at 0x1053F8 (data section)
# Let's look at its context
print(f'\n=== Context around SXA_MVSPINFO/TIME in exe (0x1053C0-0x105480) ===')
for off in range(0x1053C0, 0x105480, 16):
    chunk = exe[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f'  0x{off:06X}: {hex_s}  {asc}')

# Look for references to the primary SRAM data block offset
# The unlock flags in save are at offset 0x0068 from save start (0x0020)
# i.e., at save address 0x0048 from the block start
# Total save offset = 0x0068
# SRAM starts at 0x80200000 or 0xA0200000
# So the unlock flags would be at SRAM + 0x0068
for sram_base in [0x80200000, 0xA0200000]:
    for flag_off in [0x0020, 0x0068, 0x2020]:
        addr = sram_base + flag_off
        pat = struct.pack('<I', addr)
        pos = 0
        matches = []
        while True:
            pos = exe.find(pat, pos)
            if pos < 0:
                break
            matches.append(pos)
            pos += 1
        if matches:
            print(f'\n  SRAM+0x{flag_off:04X} (0x{addr:08X}): {len(matches)} refs')
            for m in matches:
                ctx = exe[max(0, m-4):min(len(exe), m+8)]
                hex_s = ' '.join(f'{b:02X}' for b in ctx)
                print(f'    0x{m:06X}: {hex_s}')
