#!/usr/bin/env python3
"""Disassemble the character availability function at file offset 0x06EF94 
   (SH-4 addr 0x8C07EE94) plus search for all callers."""
import struct

EXE_PATH = 'decrypted/ax3201p01.fmem1.dec.bak'
with open(EXE_PATH, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00
PROG_SIZE = 0x122820

def u16(off): return struct.unpack_from('<H', exe, off)[0]
def u32(off): return struct.unpack_from('<I', exe, off)[0]

def disasm(off):
    w = u16(off)
    hi4 = (w >> 12) & 0xF
    
    if w == 0x0009: return "nop"
    elif w == 0x000B: return "rts"
    elif (w & 0xF0FF) == 0x4022: return f"sts.l PR,@-R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4026: return f"lds.l @R{(w>>8)&0xF}+,PR"
    elif (w >> 8) == 0x89:
        d = w & 0xFF; d = d - 256 if d & 0x80 else d; return f"bt      0x{off+4+d*2:06X}"
    elif (w >> 8) == 0x8B:
        d = w & 0xFF; d = d - 256 if d & 0x80 else d; return f"bf      0x{off+4+d*2:06X}"
    elif (w >> 8) == 0x8D:
        d = w & 0xFF; d = d - 256 if d & 0x80 else d; return f"bt/s    0x{off+4+d*2:06X}"
    elif (w >> 8) == 0x8F:
        d = w & 0xFF; d = d - 256 if d & 0x80 else d; return f"bf/s    0x{off+4+d*2:06X}"
    elif hi4 == 0xD:
        rn = (w >> 8) & 0xF; disp = (w & 0xFF) * 4
        pa = (off + 4) & ~3; target = pa + disp
        val = u32(target) if 0 <= target < len(exe) else 0
        return f"mov.l   @(0x{disp:X},PC),R{rn}  ; [0x{target:06X}] = 0x{val:08X}"
    elif (w >> 8) == 0xC8: return f"tst     #0x{w&0xFF:02X},R0"
    elif (w >> 8) == 0xCB: return f"or      #0x{w&0xFF:02X},R0"
    elif (w >> 8) == 0xC9: return f"and     #0x{w&0xFF:02X},R0"
    elif (w >> 8) == 0x88: return f"cmp/eq  #0x{w&0xFF:02X},R0"
    elif (w & 0xF00F) == 0x200B: return f"or      R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2009: return f"and     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x200A: return f"xor     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2008: return f"tst     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2000: return f"mov.b   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2001: return f"mov.w   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x2002: return f"mov.l   R{(w>>4)&0xF},@R{(w>>8)&0xF}"
    elif (w >> 8) == 0x85:
        rm = (w >> 4) & 0xF; disp = (w & 0xF) * 2
        return f"mov.w   @(0x{disp:X},R{rm}),R0"
    elif (w >> 8) == 0x81:
        rn = (w >> 4) & 0xF; disp = (w & 0xF) * 2
        return f"mov.w   R0,@(0x{disp:X},R{rn})"
    elif (w >> 8) == 0x84:
        rm = (w >> 4) & 0xF; disp = w & 0xF
        return f"mov.b   @(0x{disp:X},R{rm}),R0"
    elif (w >> 8) == 0x80:
        rn = (w >> 4) & 0xF; disp = w & 0xF
        return f"mov.b   R0,@(0x{disp:X},R{rn})"
    elif hi4 == 0xA:
        disp = w & 0xFFF; disp = disp - 0x1000 if disp & 0x800 else disp
        return f"bra     0x{off+4+disp*2:06X}"
    elif hi4 == 0xB:
        disp = w & 0xFFF; disp = disp - 0x1000 if disp & 0x800 else disp
        return f"bsr     0x{off+4+disp*2:06X}"
    elif hi4 == 0xE:
        rn = (w >> 8) & 0xF; imm = w & 0xFF
        imm = imm - 256 if imm & 0x80 else imm
        return f"mov     #{imm},R{rn}"
    elif hi4 == 0x7:
        rn = (w >> 8) & 0xF; imm = w & 0xFF
        imm = imm - 256 if imm & 0x80 else imm
        return f"add     #{imm},R{rn}"
    elif (w & 0xF00F) == 0x6003: return f"mov     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6002: return f"mov.l   @R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6001: return f"mov.w   @R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6000: return f"mov.b   @R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x6006: return f"mov.l   @R{(w>>4)&0xF}+,R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600C: return f"extu.b  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600D: return f"extu.w  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600E: return f"exts.b  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x600F: return f"exts.w  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x5000:
        rm = (w >> 4) & 0xF; disp = (w & 0xF) * 4
        return f"mov.l   @(0x{disp:X},R{rm}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x1000:
        rn = (w >> 8) & 0xF; disp = (w & 0xF) * 4
        return f"mov.l   R{(w>>4)&0xF},@(0x{disp:X},R{rn})"
    elif (w & 0xF0FF) == 0x400B: return f"jsr     @R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x402B: return f"jmp     @R{(w>>8)&0xF}"
    elif (w & 0xFF00) == 0x9000:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        return f"mov.w   @(0x{disp*2:X},PC),R0  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9100:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        return f"mov.w   @(0x{disp*2:X},PC),R1  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9200:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        return f"mov.w   @(0x{disp*2:X},PC),R2  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xFF00) == 0x9300:
        disp = w & 0xFF; target = off + 4 + disp * 2
        val = u16(target) if 0 <= target < len(exe) else 0
        return f"mov.w   @(0x{disp*2:X},PC),R3  ; [0x{target:06X}] = 0x{val:04X}"
    elif (w & 0xF00F) == 0x300C: return f"add     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3000: return f"cmp/eq  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3002: return f"cmp/hs  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3003: return f"cmp/ge  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3006: return f"cmp/hi  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3007: return f"cmp/gt  R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000C: return f"mov.b   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000D: return f"mov.w   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000E: return f"mov.l   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4000: return f"shll    R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4001: return f"shlr    R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x4008: return f"shll2   R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x4009: return f"shlr2   R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4010: return f"dt      R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4011: return f"cmp/pz  R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4015: return f"cmp/pl  R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4028: return f"shll16  R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4029: return f"shlr16  R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x001A: return f"sts     MACL,R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x000A: return f"sts     MACH,R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x300A: return f"subc    R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x3008: return f"sub     R{(w>>4)&0xF},R{(w>>8)&0xF}"
    elif (w & 0xFF00) == 0xC700:
        return f"mova    @(0x{(w&0xFF)*4:X},PC),R0"
    elif (w & 0xF00F) == 0x000F:
        return f"mac.l   @R{(w>>4)&0xF}+,@R{(w>>8)&0xF}+"
    elif (w & 0xF0FF) == 0x400A:
        return f"lds     R{(w>>8)&0xF},MACH"
    elif (w & 0xF0FF) == 0x401A:
        return f"lds     R{(w>>8)&0xF},MACL"
    elif (w & 0xF0FF) == 0x4024:
        return f"rotcl   R{(w>>8)&0xF}"
    elif (w & 0xF0FF) == 0x4025:
        return f"rotcr   R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x000D:
        return f"mov.w   @(R0,R{(w>>4)&0xF}),R{(w>>8)&0xF}"
    elif (w & 0xF00F) == 0x300E:
        return f"addc    R{(w>>4)&0xF},R{(w>>8)&0xF}"
    return f".word   0x{w:04X}"

# Part 1: Disassemble function at 0x06EF94
print("=== Availability function at 0x06EF94 ===")
# First find its actual entry (might have prolog before)
entry = None
for off in range(0x06EF94, 0x06EF00, -2):
    w = u16(off)
    if (w & 0xF0FF) == 0x4022:
        entry = off
        break

if entry and entry < 0x06EF94:
    print(f"  Function entry at 0x{entry:06X}")
    start = entry
else:
    # Maybe 0x06EF94 IS the function entry
    print(f"  No prolog found before 0x06EF94, starting from there")
    start = 0x06EF94

for off in range(start, start + 300, 2):
    w = u16(off)
    d = disasm(off)
    marker = " <<<" if off == 0x06EF94 else ""
    print(f"  0x{off:06X}  {w:04X}  {d}{marker}")
    if w == 0x000B:  # rts
        # Print delay slot
        off2 = off + 2
        if off2 < len(exe):
            w2 = u16(off2)
            print(f"  0x{off2:06X}  {w2:04X}  {disasm(off2)}  (delay slot)")
        break

# Part 2: Find ALL callers of 0x06EF94
print("\n=== Callers of function near 0x06EF94 ===")
func_addr_sh4 = 0x8C07EE94
# Search literal pool for this address
packed = struct.pack('<I', func_addr_sh4)
pos = 0
while pos < PROG_SIZE:
    idx = exe.find(packed, pos, PROG_SIZE)
    if idx == -1:
        break
    if idx % 4 == 0:
        print(f"  Address in literal pool at 0x{idx:06X}")
        # Find mov.l that references this pool entry
        for check in range(max(0, idx - 1020), idx, 2):
            w = u16(check)
            if (w >> 12) == 0xD:
                rn = (w >> 8) & 0xF
                disp = (w & 0xFF) * 4
                pa = (check + 4) & ~3
                target = pa + disp
                if target == idx:
                    print(f"    Referenced by mov.l at 0x{check:06X} → R{rn}")
                    # Find jsr that uses this register
                    jsr_opcode = 0x400B | (rn << 8)
                    for j in range(check + 2, check + 20, 2):
                        if u16(j) & 0xF0FF == 0x400B and ((u16(j) >> 8) & 0xF) == rn:
                            print(f"      jsr @R{rn} at 0x{j:06X}")
    pos = idx + 1

# Also search BSR
for off in range(0, PROG_SIZE, 2):
    w = u16(off)
    if (w >> 12) == 0xB:
        disp = w & 0xFFF
        if disp & 0x800: disp -= 0x1000
        dest = off + 4 + disp * 2
        if abs(dest - 0x06EF94) <= 4:
            print(f"  BSR at 0x{off:06X} → 0x{dest:06X}")

# Part 3: Also look at what function at 0x06EF94 calls/reads
# Does it read from BRAM or from the RAM PS flag area?
print("\n=== Literal pool values used by function at 0x06EF94 ===")
for off in range(start, start + 200, 4):
    val = u32(off)
    # Check if this looks like an SH-4 address
    if (val >> 24) in [0x8C, 0x00, 0xA0]:
        foff = val - BASE if (val >> 24) == 0x8C else val
        in_range = (start <= foff <= start + 200) or (0 <= foff < PROG_SIZE)
        if val > 0x8C000000 and val < 0x8D000000 and off >= start:
            print(f"  0x{off:06X}: 0x{val:08X} (file 0x{val-BASE:06X})")
