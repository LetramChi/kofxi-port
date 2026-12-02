#!/usr/bin/env python3
"""Disassemble SH-4 code around the unlock patch sites to verify context."""
import struct

EXE = 'decrypted/ax3201p01.fmem1.dec.bak'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def u16(off):
    return struct.unpack_from('<H', exe, off)[0]

def u32(off):
    return struct.unpack_from('<I', exe, off)[0]

# Simple SH-4 disassembler for common instructions
def disasm(off):
    w = u16(off)
    hi4 = (w >> 12) & 0xF
    
    if w == 0x0009:
        return "nop"
    if w == 0x000B:
        return "rts"
    if w == 0x002B:
        return "jmp     @R0"
    if w == 0x4015:
        return "cmp/pl  R0"
    
    # mov.l @(disp,PC),Rn  (0101 nnnn dddddddd)
    if hi4 == 0xD:
        rn = (w >> 8) & 0xF
        disp = (w & 0xFF) * 4
        pc_aligned = (off + 4) & ~3
        target = pc_aligned + disp
        if 0 <= target < len(exe):
            val = u32(target)
            return f"mov.l   @(0x{disp:X},PC),R{rn}  ; [0x{target:06X}] = 0x{val:08X}"
        return f"mov.l   @(0x{disp:X},PC),R{rn}"
    
    # mov.b @(disp,Rm),R0  (10000100 mmmmdddd)
    if (w >> 8) == 0x84:
        rm = (w >> 4) & 0xF
        disp = w & 0xF
        return f"mov.b   @(0x{disp:X},R{rm}),R0"
    
    # mov.w @(disp,Rm),R0  (10000101 mmmmdddd)
    if (w >> 8) == 0x85:
        rm = (w >> 4) & 0xF
        disp = (w & 0xF) * 2
        return f"mov.w   @(0x{disp:X},R{rm}),R0"
    
    # mov.b R0,@(disp,Rn)  (10000000 nnnndddd)
    if (w >> 8) == 0x80:
        rn = (w >> 4) & 0xF
        disp = w & 0xF
        return f"mov.b   R0,@(0x{disp:X},R{rn})"
    
    # mov.w R0,@(disp,Rn)  (10000001 nnnndddd)
    if (w >> 8) == 0x81:
        rn = (w >> 4) & 0xF
        disp = (w & 0xF) * 2
        return f"mov.w   R0,@(0x{disp:X},R{rn})"
    
    # tst #imm, R0  (11001000 iiiiiiii)
    if (w >> 8) == 0xC8:
        imm = w & 0xFF
        return f"tst     #0x{imm:02X},R0"
    
    # or #imm, R0  (11001011 iiiiiiii)
    if (w >> 8) == 0xCB:
        imm = w & 0xFF
        return f"or      #0x{imm:02X},R0"
    
    # and #imm, R0
    if (w >> 8) == 0xC9:
        imm = w & 0xFF
        return f"and     #0x{imm:02X},R0"
    
    # xor #imm, R0
    if (w >> 8) == 0xCA:
        imm = w & 0xFF
        return f"xor     #0x{imm:02X},R0"
    
    # extu.b Rm, Rn  (0110 nnnn mmmm 1100)
    if (w & 0xF00F) == 0x600C:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"extu.b  R{rm},R{rn}"
    
    # extu.w Rm, Rn
    if (w & 0xF00F) == 0x600D:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"extu.w  R{rm},R{rn}"
    
    # bt disp  (10001001 dddddddd)
    if (w >> 8) == 0x89:
        disp = w & 0xFF
        if disp & 0x80:
            disp -= 256
        target = off + 4 + disp * 2
        return f"bt      0x{target:06X}  (disp={disp})"
    
    # bf disp  (10001011 dddddddd)
    if (w >> 8) == 0x8B:
        disp = w & 0xFF
        if disp & 0x80:
            disp -= 256
        target = off + 4 + disp * 2
        return f"bf      0x{target:06X}  (disp={disp})"
    
    # bt/s disp  (10001101 dddddddd)
    if (w >> 8) == 0x8D:
        disp = w & 0xFF
        if disp & 0x80:
            disp -= 256
        target = off + 4 + disp * 2
        return f"bt/s    0x{target:06X}  (disp={disp})"
    
    # bf/s disp  (10001111 dddddddd)
    if (w >> 8) == 0x8F:
        disp = w & 0xFF
        if disp & 0x80:
            disp -= 256
        target = off + 4 + disp * 2
        return f"bf/s    0x{target:06X}  (disp={disp})"
    
    # bra disp
    if hi4 == 0xA:
        disp = w & 0xFFF
        if disp & 0x800:
            disp -= 0x1000
        target = off + 4 + disp * 2
        return f"bra     0x{target:06X}  (disp={disp})"
    
    # bsr disp
    if hi4 == 0xB:
        disp = w & 0xFFF
        if disp & 0x800:
            disp -= 0x1000
        target = off + 4 + disp * 2
        return f"bsr     0x{target:06X}  (disp={disp})"
    
    # jsr @Rn (0100nnnn00001011)
    if (w & 0xF0FF) == 0x400B:
        rn = (w >> 8) & 0xF
        return f"jsr     @R{rn}"
    
    # mov Rm, Rn  (0110 nnnn mmmm 0011)
    if (w & 0xF00F) == 0x6003:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"mov     R{rm},R{rn}"
    
    # add Rm, Rn (0011nnnnmmmm1100)
    if (w & 0xF00F) == 0x300C:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"add     R{rm},R{rn}"
    
    # add #imm, Rn (0111nnnniiiiiiii)
    if hi4 == 0x7:
        rn = (w >> 8) & 0xF
        imm = w & 0xFF
        if imm & 0x80:
            imm -= 256
        return f"add     #{imm},R{rn}"
    
    # mov #imm, Rn (1110nnnniiiiiiii)
    if hi4 == 0xE:
        rn = (w >> 8) & 0xF
        imm = w & 0xFF
        if imm & 0x80:
            imm -= 256
        return f"mov     #{imm},R{rn}"
    
    # cmp/eq Rm, Rn
    if (w & 0xF00F) == 0x3000:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"cmp/eq  R{rm},R{rn}"
    
    # cmp/eq #imm, R0
    if (w >> 8) == 0x88:
        imm = w & 0xFF
        return f"cmp/eq  #{imm},R0"
    
    # mov.l Rm,@Rn
    if (w & 0xF00F) == 0x2002:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"mov.l   R{rm},@R{rn}"
    
    # mov.l @Rm,Rn
    if (w & 0xF00F) == 0x6002:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"mov.l   @R{rm},R{rn}"
    
    # mov.l @Rm+,Rn
    if (w & 0xF00F) == 0x6006:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"mov.l   @R{rm}+,R{rn}"
    
    # mov.l Rm,@-Rn
    if (w & 0xF00F) == 0x2006:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"mov.l   R{rm},@-R{rn}"
    
    # sts PR, Rn (0000nnnn00101010)
    if (w & 0xF0FF) == 0x002A:
        rn = (w >> 8) & 0xF
        return f"sts     PR,R{rn}"
    
    # lds Rn, PR (0100nnnn00101010)
    if (w & 0xF0FF) == 0x402A:
        rn = (w >> 8) & 0xF
        return f"lds     R{rn},PR"
    
    # sts.l PR, @-Rn
    if (w & 0xF0FF) == 0x4022:
        rn = (w >> 8) & 0xF
        return f"sts.l   PR,@-R{rn}"
    
    # lds.l @Rn+, PR
    if (w & 0xF0FF) == 0x4026:
        rn = (w >> 8) & 0xF
        return f"lds.l   @R{rn}+,PR"
    
    # or Rm, Rn
    if (w & 0xF00F) == 0x200B:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"or      R{rm},R{rn}"
    
    # shll Rn
    if (w & 0xF0FF) == 0x4000:
        rn = (w >> 8) & 0xF
        return f"shll    R{rn}"
    
    # shlr Rn
    if (w & 0xF0FF) == 0x4001:
        rn = (w >> 8) & 0xF
        return f"shlr    R{rn}"
    
    # dt Rn (decrement and test)
    if (w & 0xF0FF) == 0x4010:
        rn = (w >> 8) & 0xF
        return f"dt      R{rn}"
    
    # swap.b Rm, Rn
    if (w & 0xF00F) == 0x6008:
        rn = (w >> 8) & 0xF
        rm = (w >> 4) & 0xF
        return f"swap.b  R{rm},R{rn}"
    
    return f".word   0x{w:04X}"

# Disassemble a range
def disasm_range(start, end, patch_offsets=None):
    if patch_offsets is None:
        patch_offsets = set()
    for off in range(start, end, 2):
        w = u16(off)
        marker = " <<<PATCH" if off in patch_offsets else ""
        instr = disasm(off)
        print(f"  0x{off:06X}  {w:04X}  {instr}{marker}")

# Cluster 1 patch offsets (from exe_editor.py)
cluster1_bt = [0x06B0B8, 0x06B0C4, 0x06B0D0, 0x06B0DC, 0x06B0E8, 0x06B0F6, 0x06B104, 0x06B124]
cluster2_bt = [0x06C788, 0x06C794, 0x06C7A0, 0x06C7AC, 0x06C7B8, 0x06C7C6, 0x06C7D4, 0x06C7F4]

print("=" * 80)
print("CLUSTER 1 — Full function context")
print("=" * 80)

# Show broader context: from function entry to end
# Let's find the function boundary by looking for rts before the first patch
# and after the last patch
start = 0x06B080  # well before first patch
end = 0x06B140    # after last patch

disasm_range(start, end, set(cluster1_bt))

print()
print("=" * 80)
print("CLUSTER 2 — Full function context")
print("=" * 80)

start2 = 0x06C750  # well before first patch
end2 = 0x06C810    # after last patch

disasm_range(start2, end2, set(cluster2_bt))

# Also look at what calls these functions
print()
print("=" * 80)
print("CLUSTER 3 (0x0713BE-0x07142E) — Index conversion code")  
print("=" * 80)
disasm_range(0x071390, 0x071440, set())

# Check what's at the bt targets - where do the branches go?
print()
print("=" * 80)
print("BT targets (where the bt branches to in Cluster 1)") 
print("=" * 80)
for bt_off in cluster1_bt:
    w = u16(bt_off)
    disp = w & 0xFF
    if disp & 0x80:
        disp -= 256
    target = bt_off + 4 + disp * 2
    print(f"  bt@0x{bt_off:06X}  insn=0x{w:04X}  target=0x{target:06X}")

print()
print("BT targets (Cluster 2)") 
for bt_off in cluster2_bt:
    w = u16(bt_off)
    disp = w & 0xFF
    if disp & 0x80:
        disp -= 256
    target = bt_off + 4 + disp * 2
    print(f"  bt@0x{bt_off:06X}  insn=0x{w:04X}  target=0x{target:06X}")
