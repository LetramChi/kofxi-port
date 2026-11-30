#!/usr/bin/env python3
"""
Find SH-4 code that tests PS character bitmasks.
PS characters use bitmasks 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80.
SH-4 'tst #imm, R0' = opcode 0xC8xx (little-endian: xx C8).
Look for clusters where multiple bitmasks are tested nearby.
"""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00
prog_size = 0x122820

masks = [0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80]

# Search for tst #mask, R0 instructions within the program area
# SH-4: 'tst #imm8, R0' = 0xC8<imm8>
# In little-endian memory: <imm8> C8
print("=== Searching for tst #mask, R0 instructions ===\n")

found_by_mask = {}
for m in masks:
    pattern = bytes([m, 0xC8])
    positions = []
    pos = 0x100  # skip header
    while pos < prog_size:
        pos = exe.find(pattern, pos, prog_size)
        if pos == -1:
            break
        # Must be 2-byte aligned
        if pos % 2 == 0:
            positions.append(pos)
        pos += 2
    found_by_mask[m] = positions
    print(f"  tst #0x{m:02X}, R0: {len(positions)} occurrences")

# Find clusters where multiple masks appear within 64 bytes of each other
print("\n=== Clusters of tst instructions ===\n")
all_hits = []
for m, positions in found_by_mask.items():
    for p in positions:
        all_hits.append((p, m))
all_hits.sort()

# Find regions where 3+ different masks appear within 128 bytes
WINDOW = 128
clusters = []
for i, (pos, mask) in enumerate(all_hits):
    region_masks = set()
    region_hits = []
    for j in range(len(all_hits)):
        if abs(all_hits[j][0] - pos) <= WINDOW:
            region_masks.add(all_hits[j][1])
            region_hits.append(all_hits[j])
    if len(region_masks) >= 3:
        start = min(h[0] for h in region_hits)
        end = max(h[0] for h in region_hits)
        # Avoid duplicates
        if not clusters or start > clusters[-1][1] + 16:
            clusters.append((start, end, sorted(region_masks)))

print(f"Found {len(clusters)} clusters with 3+ masks:\n")
for start, end, region_masks in clusters:
    mask_str = ', '.join(f'0x{m:02X}' for m in region_masks)
    print(f"  0x{start:06X}-0x{end:06X}: {len(region_masks)} masks: [{mask_str}]")
    # Show context: 32 bytes before to 32 bytes after
    ctx_start = max(0x100, start - 32) & ~1
    ctx_end = min(prog_size, end + 48) & ~1
    print(f"    Disassembly (simplified) from 0x{ctx_start:06X}:")
    for off in range(ctx_start, ctx_end, 2):
        w = struct.unpack_from('<H', exe, off)[0]
        op_hi = (w >> 12) & 0xF
        op = (w >> 8) & 0xFF
        imm8 = w & 0xFF
        imm4_lo = w & 0xF
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        
        # Decode common SH-4 instructions
        if w == 0x0009:
            s = "nop"
        elif w == 0x000B:
            s = "rts"
        elif op == 0xC8:
            s = f"tst   #0x{imm8:02X}, R0"
        elif op == 0x88:
            s = f"cmp/eq #0x{imm8:02X}, R0"
        elif op_hi == 0x8 and ((w >> 8) & 0xF) == 0x9:
            disp = w & 0xFF
            if disp & 0x80:
                disp = disp - 256
            target = off + 4 + disp * 2
            s = f"bt    0x{target:06X}"
        elif op_hi == 0x8 and ((w >> 8) & 0xF) == 0xB:
            disp = w & 0xFF
            if disp & 0x80:
                disp = disp - 256
            target = off + 4 + disp * 2
            s = f"bf    0x{target:06X}"
        elif op_hi == 0x8 and ((w >> 8) & 0xF) == 0xD:
            disp = w & 0xFF
            if disp & 0x80:
                disp = disp - 256
            target = off + 4 + disp * 2
            s = f"bt/s  0x{target:06X}"
        elif op_hi == 0x8 and ((w >> 8) & 0xF) == 0xF:
            disp = w & 0xFF
            if disp & 0x80:
                disp = disp - 256
            target = off + 4 + disp * 2
            s = f"bf/s  0x{target:06X}"
        elif op_hi == 0xD:
            n = (w >> 8) & 0xF
            disp = w & 0xFF
            addr = (off & ~3) + 4 + disp * 4
            if addr + 4 <= len(exe):
                val = struct.unpack_from('<I', exe, addr)[0]
                s = f"mov.l @(0x{addr:06X}), R{n}  ; =0x{val:08X}"
            else:
                s = f"mov.l @(0x{addr:06X}), R{n}"
        elif op_hi == 0x6 and imm4_lo == 0x0:
            n = (w >> 8) & 0xF
            m = (w >> 4) & 0xF
            s = f"mov.b @R{m}, R{n}"
        elif op_hi == 0x6 and imm4_lo == 0xC:
            n = (w >> 8) & 0xF
            m = (w >> 4) & 0xF
            s = f"extu.b R{m}, R{n}"
        elif op_hi == 0x6 and imm4_lo == 0x3:
            n = (w >> 8) & 0xF
            m = (w >> 4) & 0xF
            s = f"mov   R{m}, R{n}"
        elif op_hi == 0x2 and imm4_lo == 0x9:
            n = (w >> 8) & 0xF
            m = (w >> 4) & 0xF
            s = f"and   R{m}, R{n}"
        elif op_hi == 0xE:
            n = (w >> 8) & 0xF
            imm = w & 0xFF
            if imm & 0x80:
                imm = imm - 256
            s = f"mov   #{imm}, R{n}"
        elif op_hi == 0xA:
            disp = w & 0xFFF
            if disp & 0x800:
                disp = disp - 4096
            target = off + 4 + disp * 2
            s = f"bra   0x{target:06X}"
        elif op_hi == 0xB:
            disp = w & 0xFFF
            if disp & 0x800:
                disp = disp - 4096
            target = off + 4 + disp * 2
            s = f"bsr   0x{target:06X}"
        elif op_hi == 0x4 and imm4_lo == 0xB:
            n = (w >> 8) & 0xF
            s = f"jsr   @R{n}"
        elif op_hi == 0x4 and imm4_lo == 0x2 and rm == 0xB:
            n = (w >> 8) & 0xF
            s = f"jmp   @R{n}"
        elif op == 0xC9:
            s = f"and   #0x{imm8:02X}, R0"
        elif op == 0xCB:
            s = f"or    #0x{imm8:02X}, R0"
        else:
            s = f"0x{w:04X}"
        
        marker = " <---" if w & 0xFF00 == 0xC800 and (w & 0xFF) in masks else ""
        print(f"      0x{off:06X}: {w:04X}  {s}{marker}")
    print()
