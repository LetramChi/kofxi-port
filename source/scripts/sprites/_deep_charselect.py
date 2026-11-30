#!/usr/bin/env python3
"""
Deep analysis of the character select function at 0x07114C.
Focus on the flow that determines visibility of PS characters.
"""
import struct

FILE = "decrypted/ax3201p01.fmem1.dec"
SH4_BASE = 0x8C00FF00

def read_u16(data, off):
    return struct.unpack_from('<H', data, off)[0]

def read_u32(data, off):
    return struct.unpack_from('<I', data, off)[0]

def decode_sh4(w, addr, data):
    hi4 = (w >> 12) & 0xF
    lo8 = w & 0xFF
    lo4 = w & 0xF
    rn = (w >> 8) & 0xF
    rm = (w >> 4) & 0xF

    if w == 0x0009: return "nop"
    if w == 0x000B: return "rts"
    if hi4 == 0xE: 
        imm = lo8 if lo8 < 128 else lo8 - 256
        return f"mov #{imm}, R{rn}"
    if hi4 == 0xD:
        disp = lo8 * 4
        pc = (addr + 4) & ~3
        target = pc + disp
        if target + 4 <= len(data):
            lit = read_u32(data, target)
            return f"mov.l @(0x{disp:X},PC), R{rn}  ; [0x{target:06X}]=0x{lit:08X}"
        return f"mov.l @(0x{disp:X},PC), R{rn}"
    if hi4 == 0x9:
        disp = lo8 * 2
        pc = addr + 4
        target = pc + disp
        if target + 2 <= len(data):
            lit = read_u16(data, target)
            return f"mov.w @(disp,PC), R{rn}  ; [0x{target:06X}]=0x{lit:04X}"
        return f"mov.w @(disp,PC), R{rn}"
    if hi4 == 0x6 and lo4 == 0x3: return f"mov R{rm}, R{rn}"
    if hi4 == 0x6 and lo4 == 0x2: return f"mov.l @R{rm}, R{rn}"
    if hi4 == 0x6 and lo4 == 0x1: return f"mov.w @R{rm}, R{rn}"
    if hi4 == 0x6 and lo4 == 0x0: return f"mov.b @R{rm}, R{rn}"
    if hi4 == 0x6 and lo4 == 0xC: return f"extu.b R{rm}, R{rn}"
    if hi4 == 0x6 and lo4 == 0xD: return f"extu.w R{rm}, R{rn}"
    if hi4 == 0x7:
        imm = lo8 if lo8 < 128 else lo8 - 256
        return f"add #{imm}, R{rn}"
    if hi4 == 0x3 and lo4 == 0xC: return f"add R{rm}, R{rn}"
    if hi4 == 0x3 and lo4 == 0x8: return f"sub R{rm}, R{rn}"
    if hi4 == 0x3 and lo4 == 0x0: return f"cmp/eq R{rm}, R{rn}"
    if hi4 == 0x3 and lo4 == 0x7: return f"cmp/gt R{rm}, R{rn}"
    if hi4 == 0x3 and lo4 == 0x3: return f"cmp/ge R{rm}, R{rn}"
    if hi4 == 0x3 and lo4 == 0x6: return f"cmp/hi R{rm}, R{rn}"
    if hi4 == 0x3 and lo4 == 0x2: return f"cmp/hs R{rm}, R{rn}"
    if (w >> 8) == 0x88:
        imm = lo8 if lo8 < 128 else lo8 - 256
        return f"cmp/eq #{imm}, R0"
    if hi4 == 0x4 and lo8 == 0x15: return f"cmp/pl R{rn}"
    if hi4 == 0x4 and lo8 == 0x11: return f"cmp/pz R{rn}"
    if (w >> 8) == 0x89:
        disp = lo8 if lo8 < 128 else lo8 - 256
        return f"bt 0x{addr + 4 + disp*2:06X}"
    if (w >> 8) == 0x8B:
        disp = lo8 if lo8 < 128 else lo8 - 256
        return f"bf 0x{addr + 4 + disp*2:06X}"
    if (w >> 8) == 0x8D:
        disp = lo8 if lo8 < 128 else lo8 - 256
        return f"bt/s 0x{addr + 4 + disp*2:06X}"
    if (w >> 8) == 0x8F:
        disp = lo8 if lo8 < 128 else lo8 - 256
        return f"bf/s 0x{addr + 4 + disp*2:06X}"
    if hi4 == 0xA:
        disp = w & 0xFFF
        if disp >= 0x800: disp -= 0x1000
        return f"bra 0x{addr + 4 + disp*2:06X}"
    if hi4 == 0xB:
        disp = w & 0xFFF
        if disp >= 0x800: disp -= 0x1000
        return f"bsr 0x{addr + 4 + disp*2:06X}"
    if hi4 == 0x4 and lo8 == 0x0B: return f"jsr @R{rn}"
    if hi4 == 0x4 and lo8 == 0x2B: return f"jmp @R{rn}"
    if hi4 == 0x4 and lo8 == 0x22: return f"sts.l PR, @-R{rn}"
    if hi4 == 0x4 and lo8 == 0x26: return f"lds.l @R{rn}+, PR"
    if hi4 == 0x2 and lo4 == 0x8: return f"tst R{rm}, R{rn}"
    if (w >> 8) == 0xC8: return f"tst #{lo8:#04x}, R0"
    if (w >> 8) == 0xC9: return f"and #{lo8:#04x}, R0"
    if hi4 == 0x2 and lo4 == 0x9: return f"and R{rm}, R{rn}"
    if hi4 == 0x2 and lo4 == 0xB: return f"or R{rm}, R{rn}"
    if hi4 == 0x1:
        disp = lo4 * 4
        return f"mov.l R{rm}, @(0x{disp:X},R{rn})"
    if hi4 == 0x5:
        disp = lo4 * 4
        return f"mov.l @(0x{disp:X},R{rm}), R{rn}"
    if hi4 == 0x2 and lo4 == 0x2: return f"mov.l R{rm}, @R{rn}"
    if hi4 == 0x2 and lo4 == 0x1: return f"mov.w R{rm}, @R{rn}"
    if hi4 == 0x2 and lo4 == 0x0: return f"mov.b R{rm}, @R{rn}"
    if hi4 == 0x2 and lo4 == 0x6: return f"mov.l R{rm}, @-R{rn}"
    if hi4 == 0x6 and lo4 == 0x6: return f"mov.l @R{rm}+, R{rn}"
    if hi4 == 0x4 and lo8 == 0x00: return f"shll R{rn}"
    if hi4 == 0x4 and lo8 == 0x01: return f"shlr R{rn}"
    if hi4 == 0x4 and lo8 == 0x08: return f"shll2 R{rn}"
    if hi4 == 0x4 and lo8 == 0x09: return f"shlr2 R{rn}"
    if hi4 == 0x4 and lo8 == 0x18: return f"shll8 R{rn}"
    if hi4 == 0x4 and lo8 == 0x19: return f"shlr8 R{rn}"
    if hi4 == 0x4 and lo8 == 0x28: return f"shll16 R{rn}"
    if hi4 == 0x4 and lo8 == 0x10: return f"dt R{rn}"
    if hi4 == 0x4 and lo8 == 0x20: return f"shal R{rn}"
    if hi4 == 0x4 and lo8 == 0x21: return f"shar R{rn}"
    if hi4 == 0x4 and lo4 == 0xC: return f"shad R{rm}, R{rn}"
    if hi4 == 0x4 and lo4 == 0xD: return f"shld R{rm}, R{rn}"
    if hi4 == 0x0 and lo8 == 0x2A: return f"sts PR, R{rn}"
    if hi4 == 0x0 and lo8 == 0x1A: return f"sts MACL, R{rn}"
    if hi4 == 0x0 and lo8 == 0x0A: return f"sts MACH, R{rn}"
    if hi4 == 0x0 and lo4 == 0x7: return f"mul.l R{rm}, R{rn}"
    if hi4 == 0x2 and lo4 == 0xF: return f"muls.w R{rm}, R{rn}"
    if hi4 == 0x2 and lo4 == 0xE: return f"mulu.w R{rm}, R{rn}"
    if hi4 == 0x6 and lo4 == 0x7: return f"not R{rm}, R{rn}"
    if hi4 == 0x6 and lo4 == 0xB: return f"neg R{rm}, R{rn}"
    if hi4 == 0x0 and lo8 == 0x29: return f"movt R{rn}"
    if (w >> 8) == 0x80:
        rn2 = (w >> 4) & 0xF
        d = w & 0xF
        return f"mov.b R0, @(0x{d:X},R{rn2})"
    if (w >> 8) == 0x81:
        rn2 = (w >> 4) & 0xF
        d = (w & 0xF) * 2
        return f"mov.w R0, @(0x{d:X},R{rn2})"
    if (w >> 8) == 0x84:
        rm2 = (w >> 4) & 0xF
        d = w & 0xF
        return f"mov.b @(0x{d:X},R{rm2}), R0"
    if (w >> 8) == 0x85:
        rm2 = (w >> 4) & 0xF
        d = (w & 0xF) * 2
        return f"mov.w @(0x{d:X},R{rm2}), R0"
    if (w >> 8) == 0xC7:
        disp = lo8 * 4
        pc = (addr + 4) & ~3
        target = pc + disp
        return f"mova @(0x{disp:X},PC), R0  ; R0=0x{target:06X}"
    if hi4 == 0x0 and lo4 == 0xC: return f"mov.b @(R0,R{rm}), R{rn}"
    if hi4 == 0x0 and lo4 == 0xD: return f"mov.w @(R0,R{rm}), R{rn}"
    if hi4 == 0x0 and lo4 == 0xE: return f"mov.l @(R0,R{rm}), R{rn}"
    if hi4 == 0x0 and lo4 == 0x5: return f"mov.w R{rm}, @(R0,R{rn})"
    return f".word 0x{w:04X}"


def disasm_range(data, start, end):
    for off in range(start, end, 2):
        w = read_u16(data, off)
        mn = decode_sh4(w, off, data)
        sh4 = off + SH4_BASE
        print(f"  0x{off:06X} [{sh4:08X}]  {w:04X}  {mn}")


with open(FILE, "rb") as f:
    data = f.read()

# Function at 0x07114C - full disassembly with annotations
print("=" * 80)
print("FUNCTION 0x07114C - Character select slot handler")
print("=" * 80)
print()
print("Parameters: R4=player_struct, R5=slot_index, R6=current_word, R7=mask")
print()

# Find function boundaries
# Entry at 0x07114C (sts.l PR,@-R15)
# Returns at 0x07118A/0x0711AC/0x07120A 
disasm_range(data, 0x07114C, 0x07121C)

print()
print("... literals ...")
print(f"  0x0711B4: 0x{read_u16(data, 0x0711B4):04X} (mask 0x3F00)")
print(f"  0x0711B8: 0x{read_u32(data, 0x0711B8):08X} (function ptr)")
print()

# Now look at the caller - who calls 0x07114C?
print("=" * 80)
print("CALLERS of 0x07114C")
print("=" * 80)
# From earlier: BSR at 0x071138 and 0x07160C
for caller in [0x071138, 0x07160C]:
    print(f"\n--- Caller at 0x{caller:06X} ---")
    # Find function start by scanning backwards
    start = caller
    for scan in range(caller, max(caller - 0x200, 0), -2):
        if read_u16(data, scan) == 0x4F22:  # sts.l PR,@-R15
            start = scan
            break
    print(f"  Function start: 0x{start:06X}")
    # Disassemble 40 instructions from function start
    disasm_range(data, start, min(start + 120, caller + 20))

# Also look at 0x07160C context - is this a different code path?
print()
print("=" * 80)
print("CONTEXT around 2nd caller 0x07160C")
print("=" * 80)
# Scan back for function start
start2 = 0x07160C
for scan in range(0x07160C, 0x071500, -2):
    if read_u16(data, scan) == 0x4F22:
        start2 = scan
        break
print(f"Function start: 0x{start2:06X}")
disasm_range(data, start2, 0x071680)

# Also check what function 0x8C0BC664 (file 0x0AC764) does in detail
print()
print("=" * 80)
print("FUNCTION 0x0AC764 (SH4: 0x8C0BC664) - returns ptr to unlock data")
print("=" * 80)
disasm_range(data, 0x0AC764, 0x0AC790)

# Check the RAM address it loads
# D306: mov.l @(0x18,PC), R3
# PC = (0x0AC764+4)&~3 = 0x0AC768
# addr = 0x0AC768 + 0x18 = 0x0AC780
lit = read_u32(data, 0x0AC780)
print(f"\n  Returns ptr loaded from R3: *(0x{lit:08X})")
print(f"  R0 = mov.l @R3, R0 => loads pointer from RAM at 0x{lit:08X}")
print()

# KEY: Where does the data that the gate reads come from?
# The function returns a pointer, then caller reads word @(R0+0) as count
# Let me find where this count is SET in the code

# Search for writes to 0x8C35BD54 (the pointer location)
print("=" * 80)
print(f"SEARCHING for references to 0x{lit:08X} in literal pools")
print("=" * 80)
count = 0
for off in range(0x100, 0x122820, 2):
    w = read_u16(data, off)
    if (w >> 12) == 0xD:  # mov.l @(disp,PC), Rn
        disp = (w & 0xFF) * 4
        pc = (off + 4) & ~3
        lit_off = pc + disp
        if lit_off + 4 <= len(data):
            val = read_u32(data, lit_off)
            if val == lit:
                rn = (w >> 8) & 0xF
                print(f"  0x{off:06X}: mov.l @(...,PC), R{rn} → 0x{lit:08X}")
                count += 1
print(f"\n  Total references: {count}")
