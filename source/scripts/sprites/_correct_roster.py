#!/usr/bin/env python3
"""Correctly disassemble function 0x0ACF94 (SH4: 0x8C0BCE94) which is called
from 0x06D214 to get the character roster data.
Previous analysis mistakenly disassembled 0x0AC994 instead."""
import struct

DEC = "decrypted/ax3201p01.fmem1.dec"
BASE = 0x8C00FF00

with open(DEC, "rb") as f:
    data = f.read()

def decode(w, pc):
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
        val = struct.unpack_from("<I", data, addr)[0] if addr+4 <= len(data) else 0
        return f"mov.l @(0x{d*4:02X},PC), R{n}  ; [{addr:06X}]=0x{val:08X}"
    if hi == 0x9:
        n = (w >> 8) & 0xF; d = w & 0xFF
        addr = pc + 4 + d*2
        val = struct.unpack_from("<H", data, addr)[0] if addr+2 <= len(data) else 0
        return f"mov.w @(disp,PC), R{n}  ; [{addr:06X}]=0x{val:04X}"
    if hi == 0xA:
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        return f"bra 0x{pc+4+d*2:06X}"
    if hi == 0xB:
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        return f"bsr 0x{pc+4+d*2:06X}"
    if hi == 0x8:
        sub = (w >> 8) & 0xF; d = w & 0xFF
        if d > 127: d -= 256
        if sub == 9: return f"bt 0x{pc+4+d*2:06X}"
        if sub == 0xB: return f"bf 0x{pc+4+d*2:06X}"
        if sub == 0xD: return f"bt/s 0x{pc+4+d*2:06X}"
        if sub == 0xF: return f"bf/s 0x{pc+4+d*2:06X}"
        if sub == 5:
            n = (w >> 4) & 0xF; d2 = w & 0xF
            return f"mov.w @(0x{d2*2:X},R{n}), R0"
        if sub == 1:
            n = (w >> 4) & 0xF; d2 = w & 0xF
            return f"mov.w R0, @(0x{d2*2:X},R{n})"
        if sub == 4:
            n = (w >> 4) & 0xF; d2 = w & 0xF
            return f"mov.b @(0x{d2},R{n}), R0"
        if sub == 0:
            n = (w >> 4) & 0xF; d2 = w & 0xF
            return f"mov.b R0, @(0x{d2},R{n})"
    if hi == 0x4:
        n = (w >> 8) & 0xF; sub = w & 0xFF
        if sub == 0x0B: return f"jsr @R{n}"
        if sub == 0x22: return f"sts.l PR, @-R{n}"
        if sub == 0x26: return f"lds.l @R{n}+, PR"
        if sub == 0x00: return f"shll R{n}"
        if sub == 0x01: return f"shlr R{n}"
        if sub == 0x21: return f"shar R{n}"
        if sub == 0x08: return f"shll2 R{n}"
        if sub == 0x09: return f"shlr2 R{n}"
        if sub == 0x10: return f"dt R{n}"
        if sub == 0x15: return f"cmp/pl R{n}"
    if hi == 0x7:
        n = (w >> 8) & 0xF; imm = w & 0xFF
        if imm > 127: imm -= 256
        return f"add #{imm}, R{n}"
    if hi == 0x6:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 3: return f"mov R{m}, R{n}"
        if sub == 2: return f"mov.l @R{m}, R{n}"
        if sub == 1: return f"mov.w @R{m}, R{n}"
        if sub == 0: return f"mov.b @R{m}, R{n}"
        if sub == 0xD: return f"extu.w R{m}, R{n}"
        if sub == 0xC: return f"extu.b R{m}, R{n}"
        if sub == 6: return f"mov.l @R{m}+, R{n}"
        if sub == 9: return f"swap.w R{m}, R{n}"
    if hi == 0x2:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 2: return f"mov.l R{m}, @R{n}"
        if sub == 1: return f"mov.w R{m}, @R{n}"
        if sub == 0: return f"mov.b R{m}, @R{n}"
        if sub == 8: return f"tst R{m}, R{n}"
        if sub == 9: return f"and R{m}, R{n}"
        if sub == 0xE: return f"mulu.w R{m}, R{n}"
    if hi == 0x3:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        ops = {0:'cmp/eq',2:'cmp/hs',3:'cmp/ge',6:'cmp/hi',7:'cmp/gt',
               8:'sub',0xC:'add',0xE:'addc',4:'div1',0xA:'subc'}
        if sub in ops: return f"{ops[sub]} R{m}, R{n}"
    if hi == 0x1:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l R{m}, @(0x{d*4:X},R{n})"
    if hi == 0x5:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l @(0x{d*4:X},R{m}), R{n}"
    if hi == 0x0:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 7: return f"mul.l R{m}, R{n}"
        if sub == 0xC: return f"mov.b @(R0,R{m}), R{n}"
        if sub == 0xD: return f"mov.w @(R0,R{m}), R{n}"
        if sub == 0xE: return f"mov.l @(R0,R{m}), R{n}"
        if sub == 0x4: return f"mov.b R{n}, @(R0,R{m})"
        if sub == 0x5: return f"mov.w R{n}, @(R0,R{m})"
        if sub == 0xA:
            f2 = (w >> 4) & 0xF
            if f2 == 1: return f"sts MACL, R{n}"
            if f2 == 0: return f"sts MACH, R{n}"
    if hi == 0xC:
        sub = (w >> 8) & 0xF; d = w & 0xFF
        if sub == 8: return f"tst #{d}, R0"
        if sub == 9: return f"and #{d}, R0"
        if sub == 7: return f"mova @(0x{d*4:02X},PC), R0"
        if sub == 0xB: return f"or #{d}, R0"
    return f".word 0x{w:04X}"

# CORRECT function: 0x0ACF94 (SH4: 0x8C0BCE94)
print("="*80)
print("CORRECT FUNCTION 0x0ACF94 (SH4: 0x8C0BCE94)")
print("Called from 0x06D214 to get character roster data")
print("="*80)
for i in range(100):
    off = 0x0ACF94 + i*2
    if off >= len(data)-1: break
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  0x{off:06X} [{off+BASE:08X}]  {w:04X}  {decode(w, off)}")

# Also check the BSR target from this function
# Find first BSR in the function
for i in range(100):
    off = 0x0ACF94 + i*2
    if off >= len(data)-1: break
    w = struct.unpack_from("<H", data, off)[0]
    if (w >> 12) == 0xB:
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        target = off + 4 + d*2
        print(f"\n  -> BSR target: 0x{target:06X} (SH4: 0x{target+BASE:08X})")
        print(f"\n  Disassembling sub-function at 0x{target:06X}:")
        for j in range(50):
            off2 = target + j*2
            if off2 >= len(data)-1: break
            w2 = struct.unpack_from("<H", data, off2)[0]
            print(f"    0x{off2:06X} [{off2+BASE:08X}]  {w2:04X}  {decode(w2, off2)}")
        break

# Also verify: what does output_struct[4] contain? 
# In 0x06D214 at 0x06D280: mov.w R0, @(0x4,R3) where R3=output_ptr
# R0 comes from byte at SP+0x0A (decimal 10 = 0x0A)
# Let me check: what was written at SP+0x0A?
print(f"\n{'='*80}")
print("TRACING: What goes into output_struct offset 4 (= slot_index for 0x07114C)")
print("="*80)
print("In 0x06D214:")
print("  0x06D27A: R3 = @(0x10,R15) = output_struct_ptr")
print("  0x06D27C: R0 = byte @(0xA, R15) = SP+10")
print("  0x06D27E: extu.b R0, R0")
print("  0x06D280: mov.w R0, @(0x4, R3) = output_struct[4] = R0")
print()
print("But what is at SP+0xA? Let's check the stack layout:")
print("  SP-28 allocated (0x1C = 28)")
print("  SP+0x1A (26): R4 (word) = cursor position")
print("  SP+0x14 (20): R5 (long) = original param") 
print("  SP+0x10 (16): R6 (long) = output buffer ptr")
print("  SP+0x0C (12): return value from 0x8C0BCE94 (long ptr)")
print()
print("  SP+0x0A (10) = part of the SP+0x08 region")
print()
print("Looking for writes to SP+0x0A or SP+0x08:")

# Search in function 0x06D214 for stores to SP+8 or SP+10
for off in range(0x06D214, 0x06D580, 2):
    w = struct.unpack_from("<H", data, off)[0]
    # mov.w R0, @(disp, Rn) = 81nd where n=F
    if (w & 0xFF0F) == 0x81F0:
        d = (w >> 4) & 0xF
        print(f"  0x{off:06X}: mov.w R0, @(0x{d*2:X}, R15) → SP+{d*2}")
    # mov.l Rm, @(disp, Rn) = 1nmd where n=F
    if (w >> 12) == 1 and ((w >> 8) & 0xF) == 0xF:
        m = (w >> 4) & 0xF; d = w & 0xF
        print(f"  0x{off:06X}: mov.l R{m}, @(0x{d*4:X}, R15) → SP+{d*4}")
    # mov.b R0, @(disp, Rn) = 80nd where n=F
    if (w & 0xFF0F) == 0x80F0:
        d = (w >> 4) & 0xF
        print(f"  0x{off:06X}: mov.b R0, @(0x{d}, R15) → SP+{d}")

# Now let me look at where output struct is read (offset 4) in 0x070F90
# At 0x070FC2: mov.w @(R0,R15), R4 where R0=90 → this is reading from SP+90, not output  
# The key is: after 0x06D214 returns, what does the outer function read from output_buffer+4?
# In 0x070F90: SP+40 = output buffer base
# SP+44 = output_buffer+4 → this is read as R5 for 0x07114C

print(f"\n{'='*80}")
print("CHECKING: Is slot_index REALLY from output_struct[4]?")
print("="*80)
print("In 0x070F90:")
print("  SP+40 (0x28) = output buffer start (R6 before call)")
print("  SP+44 (0x2C) = output_buffer + 4")
print("  At 0x071130: mov #44, R0")
print("  At 0x071132: mov.w @(R0,R15), R5 → R5 = word at SP+44")
print()
print("  SP+44 in 0x070F90 = SP+40 + 4 = output_buffer[4]")
print("  This field is written by 0x06D214 at 0x06D280: mov.w R0, @(0x4,R3)")
print("  where R0 = byte from SP+0xA in 0x06D214's frame")
