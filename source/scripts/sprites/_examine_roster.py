#!/usr/bin/env python3
"""Examine function 0x0AC994 (0x8C0BCE94) which returns the character roster pointer,
and trace data structures that define roster counts."""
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
        ops = {3:'mov',2:'mov.l @',1:'mov.w @',0:'mov.b @',
               0xD:'extu.w',0xC:'extu.b',6:'mov.l @+',9:'swap.w'}
        if sub in ops:
            if sub in (2,1,0): return f"mov.{'lwb'[sub]} @R{m}, R{n}"
            if sub == 6: return f"mov.l @R{m}+, R{n}"
            if sub == 3: return f"mov R{m}, R{n}"
            if sub == 0xD: return f"extu.w R{m}, R{n}"
            if sub == 0xC: return f"extu.b R{m}, R{n}"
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
               8:'sub',0xC:'add',0xE:'addc',4:'div1'}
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
        if sub == 0xA:
            f2 = (w >> 4) & 0xF
            if f2 == 1: return f"sts MACL, R{n}"
            if f2 == 0: return f"sts MACH, R{n}"
    if hi == 0xC:
        sub = (w >> 8) & 0xF; d = w & 0xFF
        if sub == 8: return f"tst #{d}, R0"
        if sub == 9: return f"and #{d}, R0"
        if sub == 7: return f"mova @(0x{d*4:02X},PC), R0"
    return f".word 0x{w:04X}"

# Disassemble function 0x0AC994 (SH4: 0x8C0BCE94)
print("="*80)
print("FUNCTION 0x0AC994 (SH4: 0x8C0BCE94) - get roster data pointer")
print("="*80)
for i in range(60):
    off = 0x0AC994 + i*2
    if off >= len(data)-1: break
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  0x{off:06X} [{off+BASE:08X}]  {w:04X}  {decode(w, off)}")

# Also look at what's around the literal at 0x0D82D0 (caller of 0x070F90)
print(f"\n{'='*80}")
print("CONTEXT around 0x0D82D0 (indirect caller of 0x070F90)")
print("="*80)
# First, read the literal value
val = struct.unpack_from("<I", data, 0x0D82D0)[0]
print(f"  Literal at 0x0D82D0 = 0x{val:08X}")
# Find the mov.l instruction that references this literal
# mov.l @(disp,PC), Rn → 0xDndd, addr = (PC & ~3) + 4 + dd*4
for off in range(0x0D8200, 0x0D8300, 2):
    w = struct.unpack_from("<H", data, off)[0]
    if (w >> 12) == 0xD:
        d = w & 0xFF
        addr = (off & ~3) + 4 + d*4
        if addr == 0x0D82D0:
            print(f"  Referenced by mov.l at 0x{off:06X}")
            # Show context
            start = max(0, off - 40)
            print(f"  Context:")
            for j in range(start, off + 20, 2):
                w2 = struct.unpack_from("<H", data, j)[0]
                mark = " <<<<" if j == off else ""
                print(f"    0x{j:06X}  {w2:04X}  {decode(w2, j)}{mark}")

# Search for value 42 (total chars including PS) near the roster data
print(f"\n{'='*80}")
print("SEARCHING for roster count values (35, 42) in data tables")
print("="*80)

# Look for word value 35 (0x0023) and 42 (0x002A) in data sections
# Data sections are typically at higher offsets
for val_search in [35, 42, 40, 47]:
    count = 0
    for off in range(0x100000, min(0x130000, len(data)-2), 2):
        w = struct.unpack_from("<H", data, off)[0]
        if w == val_search and count < 5:
            # Check if this looks like a table entry (surrounded by reasonable values)
            prev = struct.unpack_from("<H", data, off-2)[0] if off > 1 else 0
            nxt = struct.unpack_from("<H", data, off+2)[0] if off+2 < len(data) else 0
            if prev < 100 and nxt < 100:
                print(f"  word={val_search} at 0x{off:06X} (prev={prev}, next={nxt})")
                count += 1

# Also check what function 0x8C0BCE94 references
# Look at where the count word is likely stored
print(f"\n{'='*80}")
print("CHECKING TIME-RELEASE INITIALIZATION: refs near 0x0ACA00")
print("="*80)
# Look for mov #35 or similar constants in the time-release module (0x0AC000-0x0AD000)
for off in range(0x0AC000, 0x0AE000, 2):
    w = struct.unpack_from("<H", data, off)[0]
    imm = w & 0xFF
    if imm > 127: imm -= 256
    if (w >> 12) == 0xE and imm in (35, 42, 40):
        rn = (w >> 8) & 0xF
        print(f"  mov #{imm}, R{rn} at 0x{off:06X}")

# Look for the address 0x8C35BD54 and nearby addresses used for roster
print(f"\n{'='*80}")
print("LITERAL references to 0x8C35Bxxx (time-release RAM area)")
print("="*80)
for off in range(0, len(data)-4, 4):
    val2 = struct.unpack_from("<I", data, off)[0]
    if 0x8C35BC00 <= val2 <= 0x8C35C000:
        print(f"  [{off:06X}] = 0x{val2:08X}")
