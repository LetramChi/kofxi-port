#!/usr/bin/env python3
"""Search for SXA refs with correct SH-4 memory mapping: SH4 = file_offset + 0x8C00FF00"""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00  # SH4 = file_offset + BASE

print("=== Verify mapping with known pointers ===")
# Color records at 0x0FF800+ have SH4 pointers at offset+8
# Let's read a few and verify
for rec_off in [0x0FF800, 0x0FF810, 0x0FF820]:
    ptr = struct.unpack_from('<I', exe, rec_off + 8)[0]
    if (ptr >> 24) == 0x8C:
        file_off = ptr - BASE
        if 0 <= file_off < len(exe):
            # Read string at that offset
            s = exe[file_off:file_off+32].split(b'\x00')[0].decode('ascii', errors='replace')
            print(f"  Record 0x{rec_off:06X} → ptr 0x{ptr:08X} → file 0x{file_off:06X} → {s!r}")

print(f"\n=== Search for SXA string references (correct mapping) ===")
sxa_refs = {
    'SXA_MVSPTIME': 0x1053E8,
    'SXA_MVSPINFO': 0x1053F8,
    'SXA_CREDIT': 0x122860,
    'SXA_TOTAL_TIME': 0x12286B,
    'SXA_SYSTEM_SETTING': 0x12287A,
    'SXA_CREDIT_CONF': 0x12288D,
    'SXA_COIN_NUM': 0x12289D,
}

for name, file_off in sxa_refs.items():
    sh4 = file_off + BASE
    pat = struct.pack('<I', sh4)
    pos = 0
    matches = []
    while True:
        pos = exe.find(pat, pos)
        if pos < 0:
            break
        matches.append(pos)
        pos += 1
    print(f"\n  {name} (file=0x{file_off:06X}, SH4=0x{sh4:08X}): {len(matches)} refs")
    for m in matches:
        ctx = exe[max(0, m-8):min(len(exe), m+12)]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f"    0x{m:06X}: {hex_s}")
        # Check if this is a literal pool entry - look back for MOV.L instructions
        # SH-4 MOV.L @(disp,PC),Rn: opcode 1101 nnnn dddddddd
        # The literal must be 4-byte aligned

# Also look for data table pointers near SXA strings
print(f"\n=== Data table near SXA strings (0x1228B0-0x122900) ===")
for off in range(0x1228B0, 0x122900, 4):
    val = struct.unpack_from('<I', exe, off)[0]
    if (val >> 24) == 0x8C:
        file_target = val - BASE
        if 0 <= file_target < len(exe):
            s = exe[file_target:file_target+32].split(b'\x00')[0].decode('ascii', errors='replace')
            print(f"  0x{off:06X}: ptr 0x{val:08X} → file 0x{file_target:06X} → {s!r}")
    else:
        hex_bytes = ' '.join(f'{b:02X}' for b in exe[off:off+4])
        if val != 0:
            print(f"  0x{off:06X}: {hex_bytes} (0x{val:08X})")

# Search for the init table: 01 01 01 01 followed by SH4 pointer
print(f"\n=== 01 01 01 01 + SH4 pointer pattern ===")
pattern = b'\x01\x01\x01\x01'
pos = 0
while True:
    pos = exe.find(pattern, pos)
    if pos < 0:
        break
    # Check if followed by SH4 pointer
    if pos + 8 <= len(exe):
        next_val = struct.unpack_from('<I', exe, pos + 4)[0]
        if (next_val >> 24) == 0x8C:
            file_target = next_val - BASE
            ctx = exe[pos:pos+20]
            hex_s = ' '.join(f'{b:02X}' for b in ctx)
            if 0 <= file_target < len(exe):
                s = exe[file_target:file_target+32].split(b'\x00')[0].decode('ascii', errors='replace')
                print(f"  0x{pos:06X}: {hex_s} → target 0x{file_target:06X} → {s!r}")
            else:
                print(f"  0x{pos:06X}: {hex_s}")
    pos += 1

# Look for the sx_Sram and sx_SramUtl version strings
print(f"\n=== SRAM module version strings ===")
for search in [b'sx_Sram', b'sx_SramUtl']:
    pos = 0
    while True:
        pos = exe.find(search, pos)
        if pos < 0:
            break
        end = pos
        while end < len(exe) and end < pos + 64 and exe[end] != 0:
            end += 1
        s = exe[pos:end].decode('ascii', errors='replace')
        print(f"  0x{pos:06X}: {s!r}")
        # Show wider context
        for dump_off in range(max(0, pos - 32), min(len(exe), pos + 64), 16):
            chunk = exe[dump_off:dump_off+16]
            hex_s = ' '.join(f'{b:02X}' for b in chunk)
            asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
            print(f"    0x{dump_off:06X}: {hex_s}  {asc}")
        pos += 1

# Search for key SH4 addresses of SRAM with correct offsets
# SRAM at 0x80200000 / 0xA0200000
# The unlock flags at save offset 0x0068
# Depending on save layout, the game reads SRAM at base + some offset
print(f"\n=== SRAM access patterns ===")
# Each SXA block has a name like SXA_MVSPINFO and data following it
# The framework maps each block to a specific SRAM region
# Let's check what's around the SXA_MVSPINFO ref in code

# Look at the 0x1228C0 data structure more carefully
print(f"\n=== Full init data table (0x1228B0-0x122920) ===")
for off in range(0x1228B0, 0x122920, 16):
    chunk = exe[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    # Decode any SH4 pointers
    ptrs = []
    for i in range(0, min(16, len(chunk)), 4):
        if i + 4 <= len(chunk):
            val = struct.unpack_from('<I', chunk, i)[0]
            if (val >> 24) == 0x8C:
                ptrs.append(f"[0x{val:08X}→0x{val-BASE:06X}]")
    ptr_str = '  '.join(ptrs) if ptrs else ''
    print(f"  0x{off:06X}: {hex_s}  {asc}  {ptr_str}")

# Now let me look at the character selection related data
# In the debug menu, PS flags at 0x100330-0x1003A0 are strings
# But the actual ON/OFF state must be stored in a separate variable table
# Let's look for the debug variable addresses
print(f"\n=== Debug flag data references ===")
# The debug menu rendering uses color records. Let's find the debug menu records
# Debug strings start at 0x100050. As SH4: 0x100050 + 0x8C00FF00 = 0x8C10FF50
debug_base_sh4 = 0x100050 + BASE
debug_base_pat = struct.pack('<I', debug_base_sh4)
pos = 0
while True:
    pos = exe.find(debug_base_pat, pos)
    if pos < 0:
        break
    ctx = exe[max(0, pos-16):min(len(exe), pos+16)]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  Debug MUTEKI ref at 0x{pos:06X}: {hex_s}")
    pos += 1

# Also look for PS GAI (0x100330) ref
ps_gai_sh4 = 0x100330 + BASE
ps_gai_pat = struct.pack('<I', ps_gai_sh4)
pos = 0
while True:
    pos = exe.find(ps_gai_pat, pos)
    if pos < 0:
        break
    ctx = exe[max(0, pos-16):min(len(exe), pos+16)]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  PS GAI string ref at 0x{pos:06X}: {hex_s}")
    pos += 1

# Search for the Time Release settings location
# The time release type is stored somewhere and read by the unlock logic
# Let's see if the RELEASE TYPE value is stored at a known location
# First let's check what's stored at the TR data offsets
print(f"\n=== Time Release data in exe (0x100008-0x100058) ===")
for off in range(0x100008, 0x100058, 4):
    val = struct.unpack_from('<I', exe, off)[0]
    chunk = exe[off:off+4]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    print(f"  0x{off:06X}: {hex_s}  ({asc})  u32=0x{val:08X}")
