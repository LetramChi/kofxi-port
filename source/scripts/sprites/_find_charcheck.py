#!/usr/bin/env python3
"""Find character availability code by tracing NVMEM flag addresses and 
   analyzing Cluster 150 (bit→character index conversion) callers."""
import struct

EXE_PATH = 'decrypted/ax3201p01.fmem1.dec.bak'
with open(EXE_PATH, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00
PROG_SIZE = 0x122820

def u16(off): return struct.unpack_from('<H', exe, off)[0]
def u32(off): return struct.unpack_from('<I', exe, off)[0]

# ---- Part 1: Search for NVMEM character flag addresses ----
# SRAM base = 0x8C179000 (from game_settings: SRAM addr 0x8C179064, NVMEM offset 0x64)
# Character flag NVMEM offsets: 0x2C0, 0x2D0, 0x2D4, 0x2DC, 0x2E0, 0x318, 0x328, 0x32C, 0x334, 0x338
SRAM_BASE = 0x8C179000
char_flag_nvmem_offsets = [0x2C0, 0x2D0, 0x2D4, 0x2DC, 0x2E0, 0x318, 0x328, 0x32C, 0x334, 0x338]
char_flag_sram_addrs = [SRAM_BASE + off for off in char_flag_nvmem_offsets]

print("=== Part 1: Search for SRAM character flag addresses in literal pools ===")
for addr in char_flag_sram_addrs:
    nvmem_off = addr - SRAM_BASE
    # Search 4-byte aligned positions
    packed = struct.pack('<I', addr)
    pos = 0
    while pos < PROG_SIZE:
        idx = exe.find(packed, pos, PROG_SIZE)
        if idx == -1:
            break
        if idx % 2 == 0:  # Literal pools are word-aligned
            print(f"  0x{addr:08X} (NVMEM 0x{nvmem_off:03X}) found at file offset 0x{idx:06X}")
        pos = idx + 1

# Also search for the SRAM base range 0x8C1792xx - 0x8C1793xx
print("\n=== Part 1b: All literal pool values in SRAM char flag range ===")
for off in range(0, PROG_SIZE, 4):
    val = u32(off)
    if 0x8C179280 <= val <= 0x8C179380:
        nvmem = val - SRAM_BASE
        print(f"  0x{off:06X}: 0x{val:08X}  (NVMEM 0x{nvmem:03X})")

# ---- Part 2: Find function entry for Cluster 150 ----
print("\n=== Part 2: Function entry near Cluster 150 (0x0713BE) ===")
# Search backward for sts.l PR,@-R15 (function prolog)
for off in range(0x0713B0, 0x071200, -2):
    w = u16(off)
    if (w & 0xF0FF) == 0x4022:  # sts.l PR,@-Rn
        print(f"  Function prolog at 0x{off:06X}: {w:04X} sts.l PR,@-R{(w>>8)&0xF}")
        func150_start = off
        break

# Disassemble the function from entry to understand what it reads
print("\n  Disassembly of Cluster 150 function:")
for off in range(func150_start, 0x071460, 2):
    w = u16(off)
    instr = ""
    hi4 = (w >> 12) & 0xF
    if w == 0x0009: instr = "nop"
    elif w == 0x000B: instr = "rts"
    elif (w & 0xF0FF) == 0x4022: instr = f"sts.l PR,@-R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4026: instr = f"lds.l @R{(w>>8)&0xF}+,PR"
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
    elif (w >> 8) == 0x8D:
        disp = w & 0xFF
        if disp & 0x80: disp -= 256
        target = off + 4 + disp * 2
        instr = f"bt/s    0x{target:06X}"
    elif (w >> 8) == 0x8F:
        disp = w & 0xFF
        if disp & 0x80: disp -= 256
        target = off + 4 + disp * 2
        instr = f"bf/s    0x{target:06X}"
    elif hi4 == 0xD:
        rn = (w >> 8) & 0xF
        disp = (w & 0xFF) * 4
        pc_aligned = (off + 4) & ~3
        target = pc_aligned + disp
        val = u32(target) if 0 <= target < len(exe) else 0
        instr = f"mov.l   @(0x{disp:X},PC),R{rn}  ; [0x{target:06X}] = 0x{val:08X}"
    elif (w >> 8) == 0xC8: instr = f"tst     #0x{w&0xFF:02X},R0"
    elif (w >> 8) == 0xCB: instr = f"or      #0x{w&0xFF:02X},R0"
    elif (w & 0xF00F) == 0x200B: instr = f"or      R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2009: instr = f"and     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x200A: instr = f"xor     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2008: instr = f"tst     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w >> 8) == 0x85:
        rm = (w >> 4) & 0xF; disp = (w & 0xF) * 2
        instr = f"mov.w   @(0x{disp:X},R{rm}),R0"
    elif (w >> 8) == 0x81:
        rn = (w >> 4) & 0xF; disp = (w & 0xF) * 2
        instr = f"mov.w   R0,@(0x{disp:X},R{rn})"
    elif hi4 == 0xA:
        disp = w & 0xFFF
        if disp & 0x800: disp -= 0x1000
        target = off + 4 + disp * 2
        instr = f"bra     0x{target:06X}"
    elif hi4 == 0xB:
        disp = w & 0xFFF
        if disp & 0x800: disp -= 0x1000
        target = off + 4 + disp * 2
        instr = f"bsr     0x{target:06X}"
    elif hi4 == 0xE:
        rn = (w >> 8) & 0xF
        imm = w & 0xFF
        if imm & 0x80: imm -= 256
        instr = f"mov     #{imm},R{rn}"
    elif hi4 == 0x7:
        rn = (w >> 8) & 0xF
        imm = w & 0xFF
        if imm & 0x80: imm -= 256
        instr = f"add     #{imm},R{rn}"
    elif (w & 0xF00F) == 0x6003: instr = f"mov     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6002: instr = f"mov.l   @R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6001: instr = f"mov.w   @R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6000: instr = f"mov.b   @R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6006: instr = f"mov.l   @R{(w>>4)&0xF}+,R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x5000:
        rm = (w >> 4) & 0xF; disp = (w & 0xF) * 4
        instr = f"mov.l   @(0x{disp:X},R{rm}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x1000:
        rn = (w >> 8) & 0xF; disp = (w & 0xF) * 4
        instr = f"mov.l   R{(w>>4)&0xF},@(0x{disp:X},R{rn})"
    elif (w & 0xF00F) == 0x0002:
        instr = f"stc     SR/GBR/VBR/...,R{(w>>8)&0xF} (0x{w:04X})"
    elif (w & 0xF0FF) == 0x400B:
        instr = f"jsr     @R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x402B:
        instr = f"jmp     @R{(w>>8)&0xF}"
    elif (w & 0xFF00) == 0x9300:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R3  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9200:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R2  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9000:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R0  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xF00F) == 0x3003:
        instr = f"cmp/ge  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3006:
        instr = f"cmp/hi  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3000:
        instr = f"cmp/eq  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xFF00) == 0x8800:
        instr = f"cmp/eq  #0x{w&0xFF:02X},R0"
    elif (w & 0xF00F) == 0x300E:
        instr = f"addc    R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x300C:
        instr = f"add     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000C:
        instr = f"mov.b   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif hi4 == 0x8 and ((w >> 8) & 0xF) == 0x4:
        rm = (w >> 4) & 0xF; disp = (w & 0xF)
        instr = f"mov.b   @(0x{disp:X},R{rm}),R0"
    elif (w & 0xF00F) == 0x600C:
        instr = f"extu.b  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600D:
        instr = f"extu.w  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600E:
        instr = f"exts.b  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600F:
        instr = f"exts.w  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2001:
        instr = f"mov.w   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2000:
        instr = f"mov.b   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    else:
        instr = f".word   0x{w:04X}"
    
    marker = ""
    if off == func150_start:
        marker = " <== FUNCTION ENTRY"
    elif off == 0x0713BE:
        marker = " <== Cluster 150 start"
    
    print(f"  0x{off:06X}  {w:04X}  {instr}{marker}")
    
    # Stop at rts + delay slot
    if w == 0x000B:
        # Print the delay slot too
        off2 = off + 2
        w2 = u16(off2)
        print(f"  0x{off2:06X}  {w2:04X}  (delay slot)")
        break

# ---- Part 3: Search for callers of Cluster 150's function ----
print(f"\n=== Part 3: Callers of function at 0x{func150_start:06X} ===")
func_addr = func150_start + BASE
# BSR search
for off in range(0, PROG_SIZE, 2):
    w = u16(off)
    if (w >> 12) == 0xB:
        disp = w & 0xFFF
        if disp & 0x800: disp -= 0x1000
        dest = off + 4 + disp * 2
        if abs(dest - func150_start) <= 4:
            print(f"  BSR at 0x{off:06X} → 0x{dest:06X}")
            # Show context: 20 instructions around the BSR
            print(f"  Context around caller 0x{off:06X}:")
            for coff in range(off - 40, off + 40, 2):
                if 0 <= coff < PROG_SIZE:
                    cw = u16(coff)
                    ci = ""
                    if cw == 0x0009: ci = "nop"
                    elif (cw >> 8) == 0xC8: ci = f"tst #0x{cw&0xFF:02X},R0"
                    elif (cw >> 8) == 0x89:
                        d = cw & 0xFF
                        if d & 0x80: d -= 256
                        ci = f"bt 0x{coff+4+d*2:06X}"
                    elif (cw >> 12) == 0xD:
                        rn = (cw >> 8) & 0xF; d = (cw & 0xFF) * 4
                        pa = (coff + 4) & ~3; t = pa + d
                        v = u32(t) if 0 <= t < len(exe) else 0
                        ci = f"mov.l @(0x{d:X},PC),R{rn} ; [0x{t:06X}]=0x{v:08X}"
                    elif (cw >> 12) == 0xE:
                        ci = f"mov #{cw&0xFF},R{(cw>>8)&0xF}"
                    elif (cw >> 12) == 0xB:
                        d = cw & 0xFFF
                        if d & 0x800: d -= 0x1000
                        ci = f"bsr 0x{coff+4+d*2:06X}"
                    elif (cw & 0xF0FF) == 0x400B:
                        ci = f"jsr @R{(cw>>8)&0xF}"
                    elif (cw >> 8) == 0x85:
                        ci = f"mov.w @(0x{(cw&0xF)*2:X},R{(cw>>4)&0xF}),R0"
                    elif (cw >> 8) == 0x81:
                        ci = f"mov.w R0,@(0x{(cw&0xF)*2:X},R{(cw>>4)&0xF})"
                    elif (cw & 0xF00F) == 0x6003:
                        ci = f"mov R{(cw>>4)&0xF},R{(cw>>8)&0xF}"
                    elif (cw & 0xF00F) == 0x5000:
                        ci = f"mov.l @(0x{(cw&0xF)*4:X},R{(cw>>4)&0xF}),R{(cw>>8)&0xF}"
                    else:
                        ci = f".word 0x{cw:04X}"
                    ptr = " <<<" if coff == off else ""
                    print(f"    0x{coff:06X}  {cw:04X}  {ci}{ptr}")

# Also search for jsr with function address in literal pool
print(f"\n  Searching for function address 0x{func_addr:08X} in literal pools...")
packed = struct.pack('<I', func_addr)
pos = 0
while pos < PROG_SIZE:
    idx = exe.find(packed, pos, PROG_SIZE)
    if idx == -1:
        break
    if idx % 4 == 0:  # Literal pools are 4-byte aligned
        print(f"    Found at 0x{idx:06X}")
        # Find which mov.l references this
        for check in range(max(0, idx - 500), idx, 2):
            w = u16(check)
            if (w >> 12) == 0xD:
                rn = (w >> 8) & 0xF  
                disp = (w & 0xFF) * 4
                pa = (check + 4) & ~3
                target = pa + disp
                if target == idx:
                    print(f"      Referenced by mov.l at 0x{check:06X} → R{rn}")
    pos = idx + 1

# ---- Part 4: Look at Cluster 131 (potential availability check) ----
print("\n=== Part 4: Cluster 131 context (0x06D980-0x06DDC0) ===")
print("  Searching for function prolog before 0x06D982...")
func131_start = None
for off in range(0x06D980, 0x06D800, -2):
    w = u16(off)
    if (w & 0xF0FF) == 0x4022:
        print(f"  Function prolog at 0x{off:06X}: sts.l PR,@-R{(w>>8)&0xF}")
        func131_start = off
        break

if func131_start:
    # Check first 30 instructions of the function
    print(f"\n  First 30 instructions from 0x{func131_start:06X}:")
    for off in range(func131_start, func131_start + 60, 2):
        w = u16(off)
        ci = ""
        if w == 0x0009: ci = "nop"
        elif (w & 0xF0FF) == 0x4022: ci = f"sts.l PR,@-R{(w>>8)&0xF}"
        elif (w >> 12) == 0xD:
            rn = (w >> 8) & 0xF; d = (w & 0xFF) * 4
            pa = (off + 4) & ~3; t = pa + d
            v = u32(t) if 0 <= t < len(exe) else 0
            ci = f"mov.l @(0x{d:X},PC),R{rn} ; [0x{t:06X}]=0x{v:08X}"
        elif (w >> 12) == 0xB:
            d = w & 0xFFF
            if d & 0x800: d -= 0x1000
            ci = f"bsr 0x{off+4+d*2:06X}"
        elif (w & 0xF0FF) == 0x400B: ci = f"jsr @R{(w>>8)&0xF}"
        elif (w >> 8) == 0xC8: ci = f"tst #0x{w&0xFF:02X},R0"
        elif (w >> 8) == 0x89:
            d = w & 0xFF
            if d & 0x80: d -= 256
            ci = f"bt 0x{off+4+d*2:06X}"
        elif (w >> 12) == 0xE:
            imm = w & 0xFF
            if imm & 0x80: imm -= 256
            ci = f"mov #{imm},R{(w>>8)&0xF}"
        elif (w & 0xF00F) == 0x6003: ci = f"mov R{(w>>4)&0xF},R{(w>>8)&0xF}"
        elif (w & 0xF00F) == 0x6002: ci = f"mov.l @R{(w>>4)&0xF},R{(w>>8)&0xF}"
        elif (w & 0xF00F) == 0x5000:
            ci = f"mov.l @(0x{(w&0xF)*4:X},R{(w>>4)&0xF}),R{(w>>8)&0xF}"
        elif hi4 == 7:
            ci = f"add #{w&0xFF},R{(w>>8)&0xF}"
        else:
            ci = f".word 0x{w:04X}"
        print(f"    0x{off:06X}  {w:04X}  {ci}")

# ---- Part 5: Look for the SRAM read pattern ----
# The game likely reads character availability from a byte at SRAM addr, 
# then loads the full bitmask into R0 for the tst operations
# Search for cmp/eq #0x02, R0 near character-related code
# (since unlocked flag value is 0x02)
print("\n=== Part 5: Search for cmp/eq #2,R0 patterns near 0x06xxxx-0x07xxxx ===")
for off in range(0x060000, 0x080000, 2):
    w = u16(off)
    if w == 0x8802:  # cmp/eq #2, R0
        # Check context - look for nearby tst with our masks
        has_nearby_tst = False
        for nearby in range(off - 100, off + 100, 2):
            if 0 <= nearby < PROG_SIZE:
                nw = u16(nearby)
                if (nw >> 8) == 0xC8 and (nw & 0xFF) in [0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80]:
                    has_nearby_tst = True
                    break
        if has_nearby_tst:
            print(f"  cmp/eq #2,R0 at 0x{off:06X} (near tst with char mask)")
