#!/usr/bin/env python3
"""Disassemble the character select screen code around the callers
of the bitmask-to-index function (0x0712F8).

Goal: find WHERE the game decides to show/hide PS (hidden) characters.
"""

import struct, sys

FILE = "decrypted/ax3201p01.fmem1.dec"
SH4_BASE = 0x8C00FF00

# SH-4 disassembler (minimal, focused on relevant instructions)
def disasm(code_bytes, base_offset, start, count):
    lines = []
    for i in range(count):
        off = start + i * 2
        if off + 2 > len(code_bytes):
            break
        w = struct.unpack_from('<H', code_bytes, off)[0]
        addr = base_offset + off
        sh4 = addr + SH4_BASE
        mnemonic = decode_sh4(w, addr, code_bytes, base_offset)
        lines.append((off, addr, sh4, w, mnemonic))
    return lines

def decode_sh4(w, addr, code_bytes, base_offset):
    hi4 = (w >> 12) & 0xF
    lo8 = w & 0xFF
    lo4 = w & 0xF
    rn = (w >> 8) & 0xF
    rm = (w >> 4) & 0xF

    # nop
    if w == 0x0009: return "nop"
    # rts
    if w == 0x000B: return "rts"
    # rte
    if w == 0x002B: return "rte"
    # clrt
    if w == 0x0008: return "clrt"
    # sett
    if w == 0x0018: return "sett"
    # clrmac
    if w == 0x0028: return "clrmac"

    # mov Rm, Rn (0110 nnnn mmmm 0011)
    if hi4 == 0x6 and lo4 == 0x3:
        return f"mov R{rm}, R{rn}"
    # mov #imm, Rn (1110 nnnn iiii iiii)
    if hi4 == 0xE:
        imm = lo8 if lo8 < 128 else lo8 - 256
        return f"mov #{imm}, R{rn}"
    # mov.l @(disp,PC), Rn (1101 nnnn dddd dddd)
    if hi4 == 0xD:
        disp = lo8 * 4
        pc = (addr + 4) & ~3
        target = pc + disp
        # Try to read the literal
        try:
            lit_off = target
            if lit_off + 4 <= len(code_bytes):
                lit = struct.unpack_from('<I', code_bytes, lit_off)[0]
                return f"mov.l @(0x{disp:X},PC), R{rn}  ; [0x{target:06X}] = 0x{lit:08X}"
        except:
            pass
        return f"mov.l @(0x{disp:X},PC), R{rn}  ; [0x{target:06X}]"
    # mov.w @(disp,PC), Rn (1001 nnnn dddd dddd)
    if hi4 == 0x9:
        disp = lo8 * 2
        pc = addr + 4
        target = pc + disp
        try:
            lit_off = target
            if lit_off + 2 <= len(code_bytes):
                lit = struct.unpack_from('<H', code_bytes, lit_off)[0]
                return f"mov.w @(disp,PC), R{rn}  ; [0x{target:06X}] = 0x{lit:04X}"
        except:
            pass
        return f"mov.w @(disp,PC), R{rn}"

    # mov.l Rm, @-Rn (0010 nnnn mmmm 0110)
    if hi4 == 0x2 and lo4 == 0x6:
        return f"mov.l R{rm}, @-R{rn}"
    # mov.l @Rm+, Rn (0110 nnnn mmmm 0110)
    if hi4 == 0x6 and lo4 == 0x6:
        return f"mov.l @R{rm}+, R{rn}"
    # mov.l Rm, @(disp,Rn) (0001 nnnn mmmm dddd)
    if hi4 == 0x1:
        disp = lo4 * 4
        return f"mov.l R{rm}, @(0x{disp:X},R{rn})"
    # mov.l @(disp,Rm), Rn (0101 nnnn mmmm dddd)
    if hi4 == 0x5:
        disp = lo4 * 4
        return f"mov.l @(0x{disp:X},R{rm}), R{rn}"

    # mov.b @(R0,Rm), Rn (0000 nnnn mmmm 1100)
    if hi4 == 0x0 and lo4 == 0xC:
        return f"mov.b @(R0,R{rm}), R{rn}"
    # mov.w @(R0,Rm), Rn (0000 nnnn mmmm 1101)
    if hi4 == 0x0 and lo4 == 0xD:
        return f"mov.w @(R0,R{rm}), R{rn}"
    # mov.l @(R0,Rm), Rn (0000 nnnn mmmm 1110)
    if hi4 == 0x0 and lo4 == 0xE:
        return f"mov.l @(R0,R{rm}), R{rn}"
    # mov.b Rm, @(R0,Rn) (0000 nnnn mmmm 0100)
    if hi4 == 0x0 and lo4 == 0x4:
        return f"mov.b R{rm}, @(R0,R{rn})"
    # mov.w Rm, @(R0,Rn) (0000 nnnn mmmm 0101)
    if hi4 == 0x0 and lo4 == 0x5:
        return f"mov.w R{rm}, @(R0,R{rn})"
    # mov.l Rm, @(R0,Rn) (0000 nnnn mmmm 0110)
    if hi4 == 0x0 and lo4 == 0x6:
        return f"mov.l R{rm}, @(R0,R{rn})"

    # mov.b @Rm, Rn (0110 nnnn mmmm 0000)
    if hi4 == 0x6 and lo4 == 0x0:
        return f"mov.b @R{rm}, R{rn}"
    # mov.w @Rm, Rn (0110 nnnn mmmm 0001)
    if hi4 == 0x6 and lo4 == 0x1:
        return f"mov.w @R{rm}, R{rn}"
    # mov.l @Rm, Rn (0110 nnnn mmmm 0010)
    if hi4 == 0x6 and lo4 == 0x2:
        return f"mov.l @R{rm}, R{rn}"

    # mov.b Rm, @Rn (0010 nnnn mmmm 0000)
    if hi4 == 0x2 and lo4 == 0x0:
        return f"mov.b R{rm}, @R{rn}"
    # mov.w Rm, @Rn (0010 nnnn mmmm 0001)
    if hi4 == 0x2 and lo4 == 0x1:
        return f"mov.w R{rm}, @R{rn}"
    # mov.l Rm, @Rn (0010 nnnn mmmm 0010)
    if hi4 == 0x2 and lo4 == 0x2:
        return f"mov.l R{rm}, @R{rn}"

    # extu.b Rm, Rn (0110 nnnn mmmm 1100)
    if hi4 == 0x6 and lo4 == 0xC:
        return f"extu.b R{rm}, R{rn}"
    # extu.w Rm, Rn (0110 nnnn mmmm 1101)
    if hi4 == 0x6 and lo4 == 0xD:
        return f"extu.w R{rm}, R{rn}"
    # exts.b Rm, Rn (0110 nnnn mmmm 1110)
    if hi4 == 0x6 and lo4 == 0xE:
        return f"exts.b R{rm}, R{rn}"
    # exts.w Rm, Rn (0110 nnnn mmmm 1111)
    if hi4 == 0x6 and lo4 == 0xF:
        return f"exts.w R{rm}, R{rn}"
    # swap.b Rm, Rn (0110 nnnn mmmm 1000)
    if hi4 == 0x6 and lo4 == 0x8:
        return f"swap.b R{rm}, R{rn}"

    # add Rm, Rn (0011 nnnn mmmm 1100)
    if hi4 == 0x3 and lo4 == 0xC:
        return f"add R{rm}, R{rn}"
    # add #imm, Rn (0111 nnnn iiii iiii)
    if hi4 == 0x7:
        imm = lo8 if lo8 < 128 else lo8 - 256
        return f"add #{imm}, R{rn}"
    # sub Rm, Rn (0011 nnnn mmmm 1000)
    if hi4 == 0x3 and lo4 == 0x8:
        return f"sub R{rm}, R{rn}"

    # cmp/eq #imm, R0 (10001000 iiiiiiii)
    if (w >> 8) == 0x88:
        imm = lo8 if lo8 < 128 else lo8 - 256
        return f"cmp/eq #{imm}, R0"
    # cmp/eq Rm, Rn (0011 nnnn mmmm 0000)
    if hi4 == 0x3 and lo4 == 0x0:
        return f"cmp/eq R{rm}, R{rn}"
    # cmp/gt Rm, Rn (0011 nnnn mmmm 0111)
    if hi4 == 0x3 and lo4 == 0x7:
        return f"cmp/gt R{rm}, R{rn}"
    # cmp/ge Rm, Rn (0011 nnnn mmmm 0011)
    if hi4 == 0x3 and lo4 == 0x3:
        return f"cmp/ge R{rm}, R{rn}"
    # cmp/hi Rm, Rn (0011 nnnn mmmm 0110)
    if hi4 == 0x3 and lo4 == 0x6:
        return f"cmp/hi R{rm}, R{rn}"
    # cmp/hs Rm, Rn (0011 nnnn mmmm 0010)
    if hi4 == 0x3 and lo4 == 0x2:
        return f"cmp/hs R{rm}, R{rn}"
    # cmp/pl Rn (0100 nnnn 00010101)
    if hi4 == 0x4 and lo8 == 0x15:
        return f"cmp/pl R{rn}"
    # cmp/pz Rn (0100 nnnn 00010001)
    if hi4 == 0x4 and lo8 == 0x11:
        return f"cmp/pz R{rn}"

    # tst #imm, R0 (11001000 iiiiiiii)
    if (w >> 8) == 0xC8:
        return f"tst #{lo8:#04x}, R0"
    # tst Rm, Rn (0010 nnnn mmmm 1000)
    if hi4 == 0x2 and lo4 == 0x8:
        return f"tst R{rm}, R{rn}"
    # and #imm, R0 (11001001 iiiiiiii)
    if (w >> 8) == 0xC9:
        return f"and #{lo8:#04x}, R0"
    # and Rm, Rn (0010 nnnn mmmm 1001)
    if hi4 == 0x2 and lo4 == 0x9:
        return f"and R{rm}, R{rn}"
    # or #imm, R0 (11001011 iiiiiiii)
    if (w >> 8) == 0xCB:
        return f"or #{lo8:#04x}, R0"
    # or Rm, Rn (0010 nnnn mmmm 1011)
    if hi4 == 0x2 and lo4 == 0xB:
        return f"or R{rm}, R{rn}"
    # xor Rm, Rn (0010 nnnn mmmm 1010)
    if hi4 == 0x2 and lo4 == 0xA:
        return f"xor R{rm}, R{rn}"
    # not Rm, Rn (0110 nnnn mmmm 0111)
    if hi4 == 0x6 and lo4 == 0x7:
        return f"not R{rm}, R{rn}"

    # shlr Rn (0100 nnnn 00000001)
    if hi4 == 0x4 and lo8 == 0x01:
        return f"shlr R{rn}"
    # shal Rn (0100 nnnn 00100000)
    if hi4 == 0x4 and lo8 == 0x20:
        return f"shal R{rn}"
    # shar Rn (0100 nnnn 00100001)
    if hi4 == 0x4 and lo8 == 0x21:
        return f"shar R{rn}"
    # shll Rn (0100 nnnn 00000000)
    if hi4 == 0x4 and lo8 == 0x00:
        return f"shll R{rn}"
    # shll2 Rn
    if hi4 == 0x4 and lo8 == 0x08:
        return f"shll2 R{rn}"
    # shlr2 Rn
    if hi4 == 0x4 and lo8 == 0x09:
        return f"shlr2 R{rn}"
    # shll8 Rn
    if hi4 == 0x4 and lo8 == 0x18:
        return f"shll8 R{rn}"
    # shlr8 Rn
    if hi4 == 0x4 and lo8 == 0x19:
        return f"shlr8 R{rn}"
    # shll16 Rn
    if hi4 == 0x4 and lo8 == 0x28:
        return f"shll16 R{rn}"
    # shlr16 Rn
    if hi4 == 0x4 and lo8 == 0x29:
        return f"shlr16 R{rn}"
    # shld Rm, Rn (0100 nnnn mmmm 1101)
    if hi4 == 0x4 and lo4 == 0xD:
        return f"shld R{rm}, R{rn}"
    # shad Rm, Rn (0100 nnnn mmmm 1100)
    if hi4 == 0x4 and lo4 == 0xC:
        return f"shad R{rm}, R{rn}"

    # rotl Rn (0100 nnnn 00000100)
    if hi4 == 0x4 and lo8 == 0x04:
        return f"rotl R{rn}"
    # rotr Rn (0100 nnnn 00000101)
    if hi4 == 0x4 and lo8 == 0x05:
        return f"rotr R{rn}"

    # dt Rn (0100 nnnn 00010000)
    if hi4 == 0x4 and lo8 == 0x10:
        return f"dt R{rn}"

    # bf disp (10001011 dddddddd)
    if (w >> 8) == 0x8B:
        disp = lo8 if lo8 < 128 else lo8 - 256
        target = addr + 4 + disp * 2
        return f"bf 0x{target:06X}"
    # bt disp (10001001 dddddddd)
    if (w >> 8) == 0x89:
        disp = lo8 if lo8 < 128 else lo8 - 256
        target = addr + 4 + disp * 2
        return f"bt 0x{target:06X}"
    # bf/s disp (10001111 dddddddd)
    if (w >> 8) == 0x8F:
        disp = lo8 if lo8 < 128 else lo8 - 256
        target = addr + 4 + disp * 2
        return f"bf/s 0x{target:06X}"
    # bt/s disp (10001101 dddddddd)
    if (w >> 8) == 0x8D:
        disp = lo8 if lo8 < 128 else lo8 - 256
        target = addr + 4 + disp * 2
        return f"bt/s 0x{target:06X}"

    # bra disp (1010 dddd dddddddd)
    if hi4 == 0xA:
        disp = w & 0xFFF
        if disp >= 0x800: disp -= 0x1000
        target = addr + 4 + disp * 2
        return f"bra 0x{target:06X}"
    # bsr disp (1011 dddd dddddddd)
    if hi4 == 0xB:
        disp = w & 0xFFF
        if disp >= 0x800: disp -= 0x1000
        target = addr + 4 + disp * 2
        return f"bsr 0x{target:06X}"

    # jmp @Rn (0100 nnnn 00101011)
    if hi4 == 0x4 and lo8 == 0x2B:
        return f"jmp @R{rn}"
    # jsr @Rn (0100 nnnn 00001011)
    if hi4 == 0x4 and lo8 == 0x0B:
        return f"jsr @R{rn}"

    # sts PR, Rn (0000 nnnn 00101010)
    if hi4 == 0x0 and lo8 == 0x2A:
        return f"sts PR, R{rn}"
    # sts.l PR, @-Rn (0100 nnnn 00100010)
    if hi4 == 0x4 and lo8 == 0x22:
        return f"sts.l PR, @-R{rn}"
    # lds.l @Rn+, PR (0100 nnnn 00100110)
    if hi4 == 0x4 and lo8 == 0x26:
        return f"lds.l @R{rn}+, PR"
    # lds Rm, PR (0100 mmmm 00101010)
    if hi4 == 0x4 and lo8 == 0x2A:
        return f"lds R{rn}, PR"

    # sts MACH, Rn (0000 nnnn 00001010)
    if hi4 == 0x0 and lo8 == 0x0A:
        return f"sts MACH, R{rn}"
    # sts MACL, Rn (0000 nnnn 00011010)
    if hi4 == 0x0 and lo8 == 0x1A:
        return f"sts MACL, R{rn}"
    # sts.l MACH, @-Rn
    if hi4 == 0x4 and lo8 == 0x02:
        return f"sts.l MACH, @-R{rn}"
    # sts.l MACL, @-Rn
    if hi4 == 0x4 and lo8 == 0x12:
        return f"sts.l MACL, @-R{rn}"

    # stc GBR, Rn (0000 nnnn 00010010)
    if hi4 == 0x0 and lo8 == 0x12:
        return f"stc GBR, R{rn}"

    # mul.l Rm, Rn (0000 nnnn mmmm 0111)
    if hi4 == 0x0 and lo4 == 0x7:
        return f"mul.l R{rm}, R{rn}"
    # muls.w Rm, Rn (0010 nnnn mmmm 1111)
    if hi4 == 0x2 and lo4 == 0xF:
        return f"muls.w R{rm}, R{rn}"
    # mulu.w Rm, Rn (0010 nnnn mmmm 1110)
    if hi4 == 0x2 and lo4 == 0xE:
        return f"mulu.w R{rm}, R{rn}"

    # neg Rm, Rn (0110 nnnn mmmm 1011)
    if hi4 == 0x6 and lo4 == 0xB:
        return f"neg R{rm}, R{rn}"
    # negc Rm, Rn (0110 nnnn mmmm 1010)
    if hi4 == 0x6 and lo4 == 0xA:
        return f"negc R{rm}, R{rn}"

    # movt Rn (0000 nnnn 00101001)
    if hi4 == 0x0 and lo8 == 0x29:
        return f"movt R{rn}"

    # mov.w R0, @(disp,GBR) (11000001 dddddddd)
    if (w >> 8) == 0xC1:
        disp = lo8 * 2
        return f"mov.w R0, @(0x{disp:X},GBR)"
    # mov.l R0, @(disp,GBR) (11000010 dddddddd)
    if (w >> 8) == 0xC2:
        disp = lo8 * 4
        return f"mov.l R0, @(0x{disp:X},GBR)"
    # mov.b @(disp,GBR), R0 (11000100 dddddddd)
    if (w >> 8) == 0xC4:
        disp = lo8
        return f"mov.b @(0x{disp:X},GBR), R0"
    # mov.w @(disp,GBR), R0 (11000101 dddddddd)
    if (w >> 8) == 0xC5:
        disp = lo8 * 2
        return f"mov.w @(0x{disp:X},GBR), R0"
    # mov.l @(disp,GBR), R0 (11000110 dddddddd)
    if (w >> 8) == 0xC6:
        disp = lo8 * 4
        return f"mov.l @(0x{disp:X},GBR), R0"

    # mov.b R0, @(disp,Rn) (10000000 nnnn dddd)
    if (w >> 8) & 0xFF == 0x80:
        rn2 = (w >> 4) & 0xF
        disp2 = w & 0xF
        return f"mov.b R0, @(0x{disp2:X},R{rn2})"
    # mov.w R0, @(disp,Rn) (10000001 nnnn dddd)
    if (w >> 8) & 0xFF == 0x81:
        rn2 = (w >> 4) & 0xF
        disp2 = (w & 0xF) * 2
        return f"mov.w R0, @(0x{disp2:X},R{rn2})"
    # mov.b @(disp,Rm), R0 (10000100 mmmm dddd)
    if (w >> 8) & 0xFF == 0x84:
        rm2 = (w >> 4) & 0xF
        disp2 = w & 0xF
        return f"mov.b @(0x{disp2:X},R{rm2}), R0"
    # mov.w @(disp,Rm), R0 (10000101 mmmm dddd)
    if (w >> 8) & 0xFF == 0x85:
        rm2 = (w >> 4) & 0xF
        disp2 = (w & 0xF) * 2
        return f"mov.w @(0x{disp2:X},R{rm2}), R0"

    # mova instruction (11000111 dddddddd)
    if (w >> 8) == 0xC7:
        disp = lo8 * 4
        pc = (addr + 4) & ~3
        target = pc + disp
        return f"mova @(0x{disp:X},PC), R0  ; R0 = 0x{target:06X}"

    return f".word 0x{w:04X}"


def print_disasm(lines, highlight_offsets=None):
    for off, foff, sh4, w, mn in lines:
        marker = ""
        if highlight_offsets and foff in highlight_offsets:
            marker = "  <<<<<"
        print(f"  0x{foff:06X} [0x{sh4:08X}]  {w:04X}  {mn}{marker}")


def main():
    with open(FILE, 'rb') as f:
        code = f.read()

    # Known callers of bitmask-to-index function (0x0712F8):
    # - BSR at 0x0711EA
    # - BSR at 0x0714F2

    print("=" * 80)
    print("CALLER 1: BSR to 0x0712F8 at file offset 0x0711EA")
    print("=" * 80)
    
    # Find function start (look for sts.l PR,@-R15 = 0x4F22 going backwards)
    found_start = None
    for scan in range(0x0711EA, 0x070000, -2):
        w = struct.unpack_from('<H', code, scan)[0]
        if w == 0x4F22:  # sts.l PR, @-R15
            found_start = scan
            break
    
    if found_start:
        print(f"\nFunction start (sts.l PR,@-R15) at 0x{found_start:06X}")
        # Also check 2 bytes before for potential entry
        w_before = struct.unpack_from('<H', code, found_start - 2)[0]
        print(f"  Instruction before: 0x{w_before:04X}")
    else:
        found_start = 0x071100
        print(f"\nNo sts.l PR found, starting from 0x{found_start:06X}")
    
    # Disassemble a wide range around the caller
    start = found_start
    count = 200  # ~400 bytes
    lines = disasm(code, 0, start, count)
    print_disasm(lines, {0x0711EA, 0x0712F8})

    print("\n")
    print("=" * 80)
    print("CALLER 2: BSR to 0x0712F8 at file offset 0x0714F2")
    print("=" * 80)
    
    # Find function start
    found_start2 = None
    for scan in range(0x0714F2, 0x071400, -2):
        w = struct.unpack_from('<H', code, scan)[0]
        if w == 0x4F22:
            found_start2 = scan
            break
    
    if found_start2:
        print(f"\nFunction start at 0x{found_start2:06X}")
    else:
        found_start2 = 0x071400
        print(f"\nStarting from 0x{found_start2:06X}")
    
    lines = disasm(code, 0, found_start2, 150)
    print_disasm(lines, {0x0714F2, 0x0712F8})

    print("\n")
    print("=" * 80)
    print("BITMASK-TO-INDEX FUNCTION at 0x0712F8")
    print("=" * 80)
    lines = disasm(code, 0, 0x0712F8, 60)
    print_disasm(lines)

    # Also look at what reads the PS character availability bitmask
    # The bitmask might be at a specific RAM address  
    # Let me search for code that loads values 0x01-0x80 near character select code
    print("\n")
    print("=" * 80)
    print("SEARCHING for PS-char bitmask reads near char select area (0x070000-0x074000)")
    print("=" * 80)
    
    # Look for mov.l that loads addresses we know are related
    # Also look for tst patterns with our bitmasks
    interesting = []
    for off in range(0x070000, 0x074000, 2):
        w = struct.unpack_from('<H', code, off)[0]
        # tst #imm, R0 with PS bitmask values
        if (w >> 8) == 0xC8 and (w & 0xFF) in (0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80):
            mn = decode_sh4(w, off, code, 0)
            interesting.append((off, w, mn))
        # mov.l @(disp,PC) with potential BRAM or SRAM refs
        if (w >> 12) == 0xD:
            rn = (w >> 8) & 0xF
            disp = (w & 0xFF) * 4
            pc = (off + 4) & ~3
            lit_off = pc + disp
            if lit_off + 4 <= len(code):
                lit = struct.unpack_from('<I', code, lit_off)[0]
                if lit == 0x00200000 or (0x8C179000 <= lit <= 0x8C179100):
                    mn = decode_sh4(w, off, code, 0)
                    interesting.append((off, w, mn))

    print(f"\nFound {len(interesting)} interesting instructions:")
    for off, w, mn in interesting:
        print(f"  0x{off:06X}  {w:04X}  {mn}")

    # Now look specifically at who WRITES the PS bitmask to RAM
    # Search for 'or' instructions near the bitmask code
    print("\n")
    print("=" * 80)
    print("LOOKING at what data is loaded for PS character checks")
    print("=" * 80)
    
    # The function at 0x0711EA's caller loads data from somewhere
    # Let me look at who calls 0x071100 area (the function containing 0x0711EA)
    if found_start:
        sh4_func = found_start + SH4_BASE
        func_page = sh4_func & 0xFFFFF000
        print(f"\nFunction at 0x{found_start:06X} (SH4: 0x{sh4_func:08X})")
        
        # Search for BSR to this function in code area
        print(f"\nSearching for BSR/JSR calls to 0x{found_start:06X}...")
        for scan_off in range(0x100, 0x122820, 2):
            w = struct.unpack_from('<H', code, scan_off)[0]
            if (w >> 12) == 0xB:  # BSR
                disp = w & 0xFFF
                if disp >= 0x800: disp -= 0x1000
                target = scan_off + 4 + disp * 2
                if target == found_start:
                    print(f"  BSR at 0x{scan_off:06X} -> 0x{target:06X}")
            elif (w >> 12) == 0xD:  # mov.l @(disp,PC), Rn - check for JSR
                rn = (w >> 8) & 0xF
                disp_lit = (w & 0xFF) * 4
                pc = (scan_off + 4) & ~3
                lit_off = pc + disp_lit
                if lit_off + 4 <= len(code):
                    lit = struct.unpack_from('<I', code, lit_off)[0]
                    if lit == sh4_func:
                        # Check next instruction for JSR
                        if scan_off + 2 < len(code):
                            w2 = struct.unpack_from('<H', code, scan_off + 2)[0]
                            if (w2 >> 8) & 0xFF == 0x40 and (w2 & 0xFF) == 0x0B:
                                print(f"  JSR via mov.l+jsr at 0x{scan_off:06X} -> 0x{sh4_func:08X}")


if __name__ == "__main__":
    main()
