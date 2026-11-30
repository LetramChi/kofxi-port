#!/usr/bin/env python3
"""Compare locked vs unlocked save files and find matching patterns in the executable."""
import struct, sys

SAVES_DIR = 'rom_samples/saves'
EXE_PATH  = 'decrypted/ax3201p01.fmem1.dec'

with open(f'{SAVES_DIR}/save_locked.nvmem', 'rb') as f:
    locked = f.read()
with open(f'{SAVES_DIR}/save_unlocked.nvmem', 'rb') as f:
    unlocked = f.read()
with open(EXE_PATH, 'rb') as f:
    exe = f.read()

print(f"=== Save file sizes ===")
print(f"  Locked:   {len(locked):,} bytes")
print(f"  Unlocked: {len(unlocked):,} bytes")

# Find all byte differences
print(f"\n=== Byte differences between locked and unlocked ===")
diffs = []
for i in range(min(len(locked), len(unlocked))):
    if locked[i] != unlocked[i]:
        diffs.append(i)

print(f"  Total bytes different: {len(diffs)}")
print(f"  Difference offsets:")

# Group consecutive diffs into regions
if diffs:
    regions = []
    start = diffs[0]
    prev = diffs[0]
    for d in diffs[1:]:
        if d > prev + 8:  # gap > 8 bytes = new region
            regions.append((start, prev))
            start = d
        prev = d
    regions.append((start, prev))
    
    print(f"  {len(regions)} regions of change:")
    for rs, re in regions:
        size = re - rs + 1
        print(f"\n  Region 0x{rs:04X}-0x{re:04X} ({size} bytes):")
        # Show hex dump of both
        dump_start = max(0, rs - 4) & ~0xF
        dump_end = min(len(locked), (re + 20) | 0xF) + 1
        for off in range(dump_start, dump_end, 16):
            l_chunk = locked[off:off+16]
            u_chunk = unlocked[off:off+16]
            l_hex = ' '.join(f'{b:02X}' for b in l_chunk)
            u_hex = ' '.join(f'{b:02X}' for b in u_chunk)
            l_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in l_chunk)
            u_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in u_chunk)
            # Mark if any byte in this line differs
            has_diff = any(rs <= off+j <= re and locked[off+j] != unlocked[off+j]
                         for j in range(min(16, len(l_chunk))))
            marker = " <<<" if has_diff else ""
            if has_diff:
                print(f"    LOCK 0x{off:04X}: {l_hex}  {l_asc}")
                print(f"    UNLK 0x{off:04X}: {u_hex}  {u_asc}")
            else:
                print(f"         0x{off:04X}: {l_hex}  {l_asc}")

# Dump first 256 bytes of both saves for header analysis
print(f"\n=== Save file header (first 128 bytes) ===")
for off in range(0, 128, 16):
    l_chunk = locked[off:off+16]
    u_chunk = unlocked[off:off+16]
    l_hex = ' '.join(f'{b:02X}' for b in l_chunk)
    u_hex = ' '.join(f'{b:02X}' for b in u_chunk)
    l_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in l_chunk)
    u_asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in u_chunk)
    same = "==" if l_chunk == u_chunk else "!="
    print(f"  {same} 0x{off:04X}: {l_hex}  {l_asc}")
    if l_chunk != u_chunk:
        print(f"  {same} 0x{off:04X}: {u_hex}  {u_asc}")

# Search for the changed byte patterns in the executable
print(f"\n=== Search for save data patterns in executable ===")
for rs, re in regions:
    size = re - rs + 1
    locked_pattern = locked[rs:re+1]
    unlocked_pattern = unlocked[rs:re+1]
    
    # Search for locked pattern in exe
    pos = 0
    locked_matches = []
    while pos < len(exe):
        idx = exe.find(locked_pattern, pos)
        if idx == -1:
            break
        locked_matches.append(idx)
        pos = idx + 1
    
    # Search for unlocked pattern in exe
    pos = 0
    unlocked_matches = []
    while pos < len(exe):
        idx = exe.find(unlocked_pattern, pos)
        if idx == -1:
            break
        unlocked_matches.append(idx)
        pos = idx + 1
    
    print(f"\n  Save region 0x{rs:04X}-0x{re:04X} ({size}B):")
    print(f"    Locked   data: {locked_pattern.hex()}")
    print(f"    Unlocked data: {unlocked_pattern.hex()}")
    print(f"    Locked pattern found in exe at: {['0x%06X' % m for m in locked_matches]}")
    print(f"    Unlocked pattern found in exe at: {['0x%06X' % m for m in unlocked_matches]}")
    
    # If the full pattern is not found, search for shorter fragments
    if not locked_matches and size > 4:
        print(f"    Searching fragments (4-byte windows)...")
        for frag_off in range(size - 3):
            frag = locked_pattern[frag_off:frag_off+4]
            exe_pos = 0
            while exe_pos < len(exe):
                idx = exe.find(frag, exe_pos)
                if idx == -1:
                    break
                # Only report if it's in data area (not code)
                if 0x0FF000 <= idx <= 0x110000:
                    ctx = exe[max(0,idx-4):idx+8]
                    print(f"      Fragment @save+{frag_off} [{frag.hex()}] found in exe at 0x{idx:06X}")
                exe_pos = idx + 1

# Also look at save structure - check for known strings
print(f"\n=== Search for known strings in save files ===")
for name, data_bytes in [("locked", locked), ("unlocked", unlocked)]:
    for s in [b'KOFXI', b'KOF', b'SNK', b'SYSTEM', b'CONFIG', b'RELEASE',
              b'ADEL', b'GAI\x00', b'SILB', b'JAZU', b'HAYA']:
        idx = data_bytes.find(s)
        if idx != -1:
            print(f"  {name}: '{s.decode('ascii',errors='replace')}' at 0x{idx:04X}")
