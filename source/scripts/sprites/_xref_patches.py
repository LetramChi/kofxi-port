#!/usr/bin/env python3
"""Extended SH-4 disassembly around patch clusters + cross-reference analysis."""
import struct

EXE = 'decrypted/ax3201p01.fmem1.dec.bak'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def u16(off): return struct.unpack_from('<H', exe, off)[0]
def u32(off): return struct.unpack_from('<I', exe, off)[0]
def s2f(a): return a - BASE

# Key addresses from Cluster 1 and 2
c1_data_addr = 0x8C110D70  # Literal pool entry at 0x06B094
c2_data_addr = 0x8C0140C1  # ? Let me recalculate

# Cluster 1 literal pool  
print("=== Cluster 1 Literal Pool ===")
for off in [0x06B094, 0x06B098, 0x06B09C]:
    val = u32(off)
    foff = val - BASE if (val >> 24) == 0x8C else val
    print(f"  0x{off:06X}: 0x{val:08X}  (file 0x{foff:06X})")

# Also check the mov.l at 0x06B0AC that references 0x06B118
val = u32(0x06B118)
print(f"  0x06B118: 0x{val:08X}")

# Cluster 2 literal pool
print("\n=== Cluster 2 Literal Pool ===")
for off in [0x06C760, 0x06C764, 0x06C768, 0x06C76C]:
    val = u32(off)
    foff = val - BASE if (val >> 24) == 0x8C else val
    print(f"  0x{off:06X}: 0x{val:08X}  (file 0x{foff:06X})")

val = u32(0x06C7E8)
print(f"  0x06C7E8: 0x{val:08X}")

# Check for cross-references to the function that contains Cluster 1
# The function starts somewhere before 0x06B080
# Let's search for bsr/jsr that target near 0x06B080
print("\n=== Searching for callers of Cluster 1 function ===")
# We need to find the function entry. Let's look for sts.l PR,@-R15 (function prolog)
# before 0x06B080
for off in range(0x06B070, 0x06AE00, -2):
    w = u16(off)
    if (w & 0xF0FF) == 0x4022:  # sts.l PR,@-Rn
        print(f"  Probable function entry near 0x{off:06X}: sts.l PR,@-R{(w>>8)&0xF}")
        func_start = off
        break

# Search for bsr (0xBxxx) targeting near func_start
print("\n  Searching for BSR calls to 0x{:06X}...".format(func_start))
target_addr = func_start + BASE
count = 0
for off in range(0, min(len(exe), 0x122820), 2):
    w = u16(off)
    if (w >> 12) == 0xB:  # bsr
        disp = w & 0xFFF
        if disp & 0x800:
            disp -= 0x1000
        dest = off + 4 + disp * 2
        if abs(dest - func_start) <= 16:  # within 16 bytes of function start
            print(f"    BSR at 0x{off:06X} → 0x{dest:06X}")
            count += 1
    # Also check jsr @Rn preceded by mov.l with target address
if count == 0:
    print("    No direct BSR found. Checking for indirect calls (jsr)...")
    # Search literal pool for the function address
    func_addr = func_start + BASE
    for off in range(0, min(len(exe), 0x122820), 4):
        if u32(off) == func_addr:
            print(f"    Function address 0x{func_addr:08X} found in literal pool at 0x{off:06X}")

# Look at what happens AFTER Cluster 1's bit copying (0x06B13E+)
print("\n=== Code AFTER Cluster 1 patches (0x06B13E-0x06B1C0) ===")
for off in range(0x06B13E, 0x06B1C0, 2):
    w = u16(off)
    
    # Simple disasm
    instr = ""
    hi4 = (w >> 12) & 0xF
    if w == 0x0009: instr = "nop"
    elif w == 0x000B: instr = "rts"
    elif (w >> 8) == 0x89:
        disp = w & 0xFF
        if disp & 0x80: disp -= 256
        target = off + 4 + disp * 2
        instr = f"bt      0x{target:06X}"
    elif (w >> 8) == 0x8B:
        disp = w & 0xFF
        if disp & 0x80: disp -= 256
        target = off + 4 + disp * 2
        instr = f"bf      0x{target:06X}"
    elif hi4 == 0xD:
        rn = (w >> 8) & 0xF
        disp = (w & 0xFF) * 4
        pc_aligned = (off + 4) & ~3
        target = pc_aligned + disp
        val = u32(target) if 0 <= target < len(exe) else 0
        instr = f"mov.l   @(0x{disp:X},PC),R{rn}  ; [0x{target:06X}] = 0x{val:08X}"
    elif (w >> 8) == 0xC8:
        instr = f"tst     #0x{w&0xFF:02X},R0"
    elif (w >> 8) == 0xCB:
        instr = f"or      #0x{w&0xFF:02X},R0"
    elif (w & 0xF00F) == 0x200B:
        instr = f"or      R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w >> 8) == 0x85:
        rm = (w >> 4) & 0xF
        disp = (w & 0xF) * 2
        instr = f"mov.w   @(0x{disp:X},R{rm}),R0"
    elif (w >> 8) == 0x81:
        rn = (w >> 4) & 0xF
        disp = (w & 0xF) * 2
        instr = f"mov.w   R0,@(0x{disp:X},R{rn})"
    elif hi4 == 0xA:
        disp = w & 0xFFF
        if disp & 0x800: disp -= 0x1000
        target = off + 4 + disp * 2
        instr = f"bra     0x{target:06X}"
    elif hi4 == 0xE:
        rn = (w >> 8) & 0xF
        imm = w & 0xFF
        if imm & 0x80: imm -= 256
        instr = f"mov     #{imm},R{rn}"
    elif (w & 0xF0FF) == 0x4026:
        instr = f"lds.l   @R{(w>>8)&0xF}+,PR"
    elif hi4 == 0x7:
        rn = (w >> 8) & 0xF
        imm = w & 0xFF
        if imm & 0x80: imm -= 256
        instr = f"add     #{imm},R{rn}"
    elif (w & 0xF00F) == 0x6003:
        instr = f"mov     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6002:
        instr = f"mov.l   @R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6006:
        instr = f"mov.l   @R{(w>>4)&0xF}+,R{(w>>8)&0xF}"
    elif w >> 8 == 0x93:
        disp = w & 0xFF
        target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R3  ; [0x{target:06X}] = 0x{val:04X}"
    elif w >> 8 == 0x92:
        disp = w & 0xFF
        target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R2  ; [0x{target:06X}] = 0x{val:04X}"
    elif w >> 8 == 0x91:
        disp = w & 0xFF
        target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R1  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xF00F) == 0x300C:
        instr = f"add     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2002:
        instr = f"mov.l   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    else:
        instr = f".word   0x{w:04X}"
    
    print(f"  0x{off:06X}  {w:04X}  {instr}")

# Now search for ALL tst #0x01-#0x80, R0 patterns followed by bt
print("\n=== All tst+bt clusters with masks 0x01-0x80 ===")
# Count how many times the tst+bt+or pattern appears
mask_vals = [0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80]
pattern_locs = []
for off in range(0, min(len(exe), 0x122820) - 10, 2):
    w0 = u16(off)
    if (w0 >> 8) != 0xC8:
        continue
    mask = w0 & 0xFF
    if mask not in mask_vals:
        continue
    # Check if next instruction is bt
    w1 = u16(off + 2)
    if (w1 >> 8) != 0x89:
        continue
    # Found a tst+bt. Check context
    pattern_locs.append((off, mask))

# Group into clusters (within 100 bytes of each other)
if pattern_locs:
    clusters = []
    cur_cluster = [pattern_locs[0]]
    for loc in pattern_locs[1:]:
        if loc[0] - cur_cluster[-1][0] < 200:
            cur_cluster.append(loc)
        else:
            clusters.append(cur_cluster)
            cur_cluster = [loc]
    clusters.append(cur_cluster)
    
    print(f"  Found {len(pattern_locs)} tst+bt patterns in {len(clusters)} clusters")
    for ci, cluster in enumerate(clusters):
        masks = set(m for _, m in cluster)
        # Show clusters that have 4+ unique masks
        if len(masks) >= 4:
            mask_str = ','.join(f'0x{m:02X}' for m in sorted(masks))
            print(f"\n  Cluster {ci}: {len(cluster)} patterns, {len(masks)} masks: {mask_str}")
            print(f"    Range: 0x{cluster[0][0]:06X}–0x{cluster[-1][0]:06X}")
            for off, mask in cluster:
                bt = u16(off + 2)
                disp = bt & 0xFF
                if disp & 0x80: disp -= 256
                target = off + 6 + disp * 2  # bt is at off+2
                # Check what comes after bt
                w_after = u16(off + 4)
                after_str = ""
                if (w_after >> 8) == 0x85:
                    after_str = "→ mov.w (load result)"
                elif (w_after >> 8) == 0xE0 or hi4 == 0xE:
                    rn = (w_after >> 8) & 0xF
                    imm = w_after & 0xFF
                    after_str = f"→ mov #{imm},R{rn}"
                print(f"    0x{off:06X}: tst #0x{mask:02X} + bt→0x{target:06X}  {after_str}")
