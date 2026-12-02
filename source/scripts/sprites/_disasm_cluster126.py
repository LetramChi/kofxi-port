#!/usr/bin/env python3
"""Disassemble Cluster 126 (0x06C900-0x06CC50) — likely the REAL character availability code.
   It contains BRAM (0x00200000) references AND all 8 character bitmasks."""
import struct

EXE_PATH = 'decrypted/ax3201p01.fmem1.dec.bak'
with open(EXE_PATH, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def u16(off): return struct.unpack_from('<H', exe, off)[0]
def u32(off): return struct.unpack_from('<I', exe, off)[0]

# Find function prolog before Cluster 126
print("=== Finding function entry before Cluster 126 (0x06C9E2) ===")
func_start = None
for off in range(0x06C9E0, 0x06C800, -2):
    w = u16(off)
    if (w & 0xF0FF) == 0x4022:  # sts.l PR,@-Rn
        print(f"  Function prolog at 0x{off:06X}")
        func_start = off
        break

# Disassemble from function start to 0x06CD00
start = func_start if func_start else 0x06C900
print(f"\n=== Disassembly 0x{start:06X} - 0x06CD00 ===")

# Notable addresses to annotate
bram_refs = {0x06CB04, 0x06CBA4}
tst_addrs = {0x06C9E2, 0x06C9FE, 0x06CA1A, 0x06CA6E, 0x06CAA6, 0x06CB0E, 0x06CB46, 0x06CBAE}

for off in range(start, 0x06CD00, 2):
    w = u16(off)
    instr = ""
    hi4 = (w >> 12) & 0xF
    
    if w == 0x0009: instr = "nop"
    elif w == 0x000B: instr = "rts"
    elif (w & 0xF0FF) == 0x4022: instr = f"sts.l PR,@-R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4026: instr = f"lds.l @R{(w>>8)&0xF}+,PR"
    elif (w >> 8) == 0x89:
        d = w & 0xFF
        if d & 0x80: d -= 256
        instr = f"bt      0x{off+4+d*2:06X}"
    elif (w >> 8) == 0x8B:
        d = w & 0xFF
        if d & 0x80: d -= 256
        instr = f"bf      0x{off+4+d*2:06X}"
    elif (w >> 8) == 0x8D:
        d = w & 0xFF
        if d & 0x80: d -= 256
        instr = f"bt/s    0x{off+4+d*2:06X}"
    elif (w >> 8) == 0x8F:
        d = w & 0xFF
        if d & 0x80: d -= 256
        instr = f"bf/s    0x{off+4+d*2:06X}"
    elif hi4 == 0xD:
        rn = (w >> 8) & 0xF
        disp = (w & 0xFF) * 4
        pa = (off + 4) & ~3
        target = pa + disp
        val = u32(target) if 0 <= target < len(exe) else 0
        foff = val - BASE if (val >> 24) == 0x8C else val
        instr = f"mov.l   @(0x{disp:X},PC),R{rn}  ; [0x{target:06X}] = 0x{val:08X}"
        if val == 0x00200000: instr += "  *** BRAM BASE ***"
    elif (w >> 8) == 0xC8:
        instr = f"tst     #0x{w&0xFF:02X},R0"
    elif (w >> 8) == 0xCB:
        instr = f"or      #0x{w&0xFF:02X},R0"
    elif (w >> 8) == 0xC9:
        instr = f"and     #0x{w&0xFF:02X},R0"
    elif (w & 0xF00F) == 0x200B: instr = f"or      R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2009: instr = f"and     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x200A: instr = f"xor     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2008: instr = f"tst     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2000: instr = f"mov.b   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2001: instr = f"mov.w   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2002: instr = f"mov.l   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    elif (w >> 8) == 0x85:
        rm = (w >> 4) & 0xF; disp = (w & 0xF) * 2
        instr = f"mov.w   @(0x{disp:X},R{rm}),R0"
    elif (w >> 8) == 0x81:
        rn = (w >> 4) & 0xF; disp = (w & 0xF) * 2
        instr = f"mov.w   R0,@(0x{disp:X},R{rn})"
    elif (w >> 8) == 0x84:
        rm = (w >> 4) & 0xF; disp = w & 0xF
        instr = f"mov.b   @(0x{disp:X},R{rm}),R0"
    elif (w >> 8) == 0x80:
        rn = (w >> 4) & 0xF; disp = w & 0xF
        instr = f"mov.b   R0,@(0x{disp:X},R{rn})"
    elif (w >> 8) == 0x88:
        instr = f"cmp/eq  #0x{w&0xFF:02X},R0"
    elif hi4 == 0xA:
        disp = w & 0xFFF
        if disp & 0x800: disp -= 0x1000
        instr = f"bra     0x{off+4+disp*2:06X}"
    elif hi4 == 0xB:
        disp = w & 0xFFF
        if disp & 0x800: disp -= 0x1000
        instr = f"bsr     0x{off+4+disp*2:06X}"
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
    elif (w & 0xF00F) == 0x600C: instr = f"extu.b  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600D: instr = f"extu.w  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600E: instr = f"exts.b  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600F: instr = f"exts.w  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x5000:
        rm = (w >> 4) & 0xF; disp = (w & 0xF) * 4
        instr = f"mov.l   @(0x{disp:X},R{rm}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x1000:
        rn = (w >> 8) & 0xF; disp = (w & 0xF) * 4
        instr = f"mov.l   R{(w>>4)&0xF},@(0x{disp:X},R{rn})"
    elif (w & 0xF0FF) == 0x400B: instr = f"jsr     @R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x402B: instr = f"jmp     @R{(w>>8)&0xF}"
    elif (w & 0xFF00) == 0x9000:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R0  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9100:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R1  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9200:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R2  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9300:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        instr = f"mov.w   @(0x{disp*2:X},PC),R3  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xF00F) == 0x300C: instr = f"add     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3000: instr = f"cmp/eq  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3002: instr = f"cmp/hs  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3003: instr = f"cmp/ge  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3006: instr = f"cmp/hi  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3007: instr = f"cmp/gt  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000C: instr = f"mov.b   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000D: instr = f"mov.w   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000E: instr = f"mov.l   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x4008: instr = f"shll2   R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4000: instr = f"shll    R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4001: instr = f"shlr    R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4004: instr = f"rotl    R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4005: instr = f"rotr    R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4010: instr = f"dt      R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4011: instr = f"cmp/pz  R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4015: instr = f"cmp/pl  R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4029: instr = f"shlr16  R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x4008: instr = f"shll2   R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4028: instr = f"shll16  R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x4009: instr = f"shlr2   R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000F:
        instr = f"mac.l   @R{(w>>4)&0xF}+,@R{(w>>8)&0xF}+"
    elif (w & 0xF0FF) == 0x001A: instr = f"sts     MACL,R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x000A: instr = f"sts     MACH,R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000D:
        instr = f"mov.w   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x300A:
        instr = f"subc    R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3008:
        instr = f"sub     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    else:
        instr = f".word   0x{w:04X}"
    
    # Annotations
    marker = ""
    if off in bram_refs: marker += "  *** BRAM REF ***"
    if off in tst_addrs: marker += f"  *** CLUSTER 126 ***"
    
    print(f"  0x{off:06X}  {w:04X}  {instr}{marker}")
