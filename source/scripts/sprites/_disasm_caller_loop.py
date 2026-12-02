#!/usr/bin/env python3
"""Disassemble the first caller of 0x07114C from 0x071000 to 0x071160
to find the loop structure and how slot_index is passed."""
import struct, sys

DEC = "decrypted/ax3201p01.fmem1.dec"
BASE = 0x8C00FF00  # SH4 base

def decode(w, pc):
    """Minimal SH4 disassembler for key instructions."""
    hi = (w >> 12) & 0xF
    if w == 0x0009: return "nop"
    if w == 0x000B: return "rts"
    if hi == 0xE:
        n = (w >> 8) & 0xF; imm = w & 0xFF
        if imm > 127: imm -= 256
        return f"mov #{imm}, R{n}"
    if hi == 0xD:
        n = (w >> 8) & 0xF; d = w & 0xFF
        addr = (pc & ~3) + 4 + d*4
        return f"mov.l @(0x{d*4:02X},PC), R{n}  ; [0x{addr:06X}]"
    if hi == 0x9:
        n = (w >> 8) & 0xF; d = w & 0xFF
        addr = pc + 4 + d*2
        return f"mov.w @(disp,PC), R{n}  ; [0x{addr:06X}]"
    if hi == 0xA:
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        target = pc + 4 + d*2
        return f"bra 0x{target:06X}"
    if hi == 0xB:
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        target = pc + 4 + d*2
        return f"bsr 0x{target:06X}"
    if hi == 0x8:
        sub = (w >> 8) & 0xF
        if sub == 0x9:
            d = w & 0xFF
            if d > 127: d -= 256
            target = pc + 4 + d*2
            return f"bt 0x{target:06X}"
        if sub == 0xB:
            d = w & 0xFF
            if d > 127: d -= 256
            target = pc + 4 + d*2
            return f"bf 0x{target:06X}"
        if sub == 0xD:
            d = w & 0xFF
            if d > 127: d -= 256
            target = pc + 4 + d*2
            return f"bt/s 0x{target:06X}"
        if sub == 0xF:
            d = w & 0xFF
            if d > 127: d -= 256
            target = pc + 4 + d*2
            return f"bf/s 0x{target:06X}"
        if sub == 0x5:
            n = (w >> 4) & 0xF; d = w & 0xF
            return f"mov.w @(0x{d*2:X},R{n}), R0"
        if sub == 0x1:
            n = (w >> 4) & 0xF; d = w & 0xF
            return f"mov.w R0, @(0x{d*2:X},R{n})"
    if hi == 0x4:
        n = (w >> 8) & 0xF; sub = w & 0xFF
        if sub == 0x0B: return f"jsr @R{n}"
        if sub == 0x2B: return f"jmp @R{n}"
        if sub == 0x22: return f"sts.l PR, @-R{n}"
        if sub == 0x26: return f"lds.l @R{n}+, PR"
        if sub == 0x00: return f"shll R{n}"
        if sub == 0x21: return f"shar R{n}"
        if sub == 0x01: return f"shlr R{n}"
        if sub == 0x08: return f"shll2 R{n}"
        if sub == 0x10: return f"dt R{n}"
        if sub == 0x11: return f"cmp/pz R{n}"
        if sub == 0x15: return f"cmp/pl R{n}"
    if hi == 0x6:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 0x3: return f"mov R{m}, R{n}"
        if sub == 0x2: return f"mov.l @R{m}, R{n}"
        if sub == 0x1: return f"mov.w @R{m}, R{n}"
        if sub == 0x0: return f"mov.b @R{m}, R{n}"
        if sub == 0xD: return f"extu.w R{m}, R{n}"
        if sub == 0xC: return f"extu.b R{m}, R{n}"
        if sub == 0x9: return f"swap.w R{m}, R{n}"
        if sub == 0x6: return f"mov.l @R{m}+, R{n}"
    if hi == 0x2:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 0x2: return f"mov.l R{m}, @R{n}"
        if sub == 0x1: return f"mov.w R{m}, @R{n}"
        if sub == 0x0: return f"mov.b R{m}, @R{n}"
        if sub == 0x8: return f"tst R{m}, R{n}"
        if sub == 0x9: return f"and R{m}, R{n}"
        if sub == 0xA: return f"xor R{m}, R{n}"
        if sub == 0xB: return f"or R{m}, R{n}"
        if sub == 0xE: return f"mulu.w R{m}, R{n}"
        if sub == 0xF: return f"muls.w R{m}, R{n}"
    if hi == 0x3:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        ops = {0:'cmp/eq',2:'cmp/hs',3:'cmp/ge',6:'cmp/hi',7:'cmp/gt',
               4:'div1',8:'sub',0xA:'subc',0xC:'add',0xE:'addc'}
        if sub in ops: return f"{ops[sub]} R{m}, R{n}"
    if hi == 0x7:
        n = (w >> 8) & 0xF; imm = w & 0xFF
        if imm > 127: imm -= 256
        return f"add #{imm}, R{n}"
    if hi == 0x1:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l R{m}, @(0x{d*4:X},R{n})"
    if hi == 0x5:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l @(0x{d*4:X},R{m}), R{n}"
    if hi == 0x0:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 0x7: return f"mul.l R{m}, R{n}"
        if sub == 0xC: return f"mov.b @(R0,R{m}), R{n}"
        if sub == 0xD: return f"mov.w @(R0,R{m}), R{n}"
        if sub == 0xE: return f"mov.l @(R0,R{m}), R{n}"
        if sub == 0x4: return f"mov.b R{n}, @(R0,R{m})"
        if sub == 0x5: return f"mov.w R{n}, @(R0,R{m})"
        if sub == 0x6: return f"mov.l R{n}, @(R0,R{m})"
        if sub == 0xA:
            f2 = (w >> 4) & 0xF
            if f2 == 1: return f"sts MACL, R{n}"
            if f2 == 0: return f"sts MACH, R{n}"
    if hi == 0xC:
        sub = (w >> 8) & 0xF; d = w & 0xFF
        if sub == 0x7: return f"mova @(0x{d*4:02X},PC), R0"
    return f".word 0x{w:04X}"


with open(DEC, "rb") as f:
    data = f.read()

# Disassemble 0x070F90 to 0x071160 (full first caller + into function)
start = 0x070F90
end = 0x071160
print(f"{'='*80}")
print(f"FULL FIRST CALLER 0x{start:06X} - 0x{end:06X}")
print(f"{'='*80}")
for off in range(start, end, 2):
    w = struct.unpack_from("<H", data, off)[0]
    sh4 = off + BASE
    s = decode(w, off)
    # Mark key addresses
    mark = ""
    if off == 0x071138: mark = "  <<<< BSR to 0x07114C"
    if off == 0x07116E: mark = "  <<<< bt to PS path"  
    if off == 0x07119C: mark = "  <<<< PATCHED gate"
    print(f"  0x{off:06X} [{sh4:08X}]  {w:04X}  {s}{mark}")

# Also read literal pool values referenced
print(f"\n{'='*80}")
print("LITERAL POOL VALUES")
print(f"{'='*80}")
lits = [0x071028, 0x07102C, 0x071030, 0x071034, 0x071038, 0x07103C,
        0x071040, 0x071044, 0x071048, 0x07104C, 0x071050, 0x071054,
        0x071058, 0x07105C, 0x071060, 0x071064, 0x071068, 0x07106C,
        0x071070, 0x071074, 0x071078, 0x07107C, 0x071080, 0x071084,
        0x071088, 0x07108C, 0x071090, 0x071094, 0x071098, 0x07109C,
        0x0710A0, 0x0710A4, 0x0710A8, 0x0710AC, 0x0710B0, 0x0710B4]
for addr in lits:
    if addr + 4 <= len(data):
        val = struct.unpack_from("<I", data, addr)[0]
        print(f"  [{addr:06X}] = 0x{val:08X}")

# Also read word-size literals
print(f"\nWord literals:")
wlits = [0x071094, 0x071096, 0x071098, 0x07109A, 0x07109C, 0x07109E,
         0x0710A0, 0x0710A2, 0x0710A4, 0x0710A6, 0x0710A8, 0x0710AA]
for addr in wlits:
    if addr + 2 <= len(data):
        val = struct.unpack_from("<H", data, addr)[0]
        print(f"  [{addr:06X}] = 0x{val:04X}")
