#!/usr/bin/env python3
"""Trace the character roster system:
1. Function 0x0AC8F0 - returns base pointer for roster data
2. The initialization chain that populates roster counts
3. Search for static character roster tables in ROM"""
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
    return f".word 0x{w:04X}"

# 1. Function 0x0AC8F0
print("="*80)
print("FUNCTION 0x0AC8F0 (SH4: 0x8C0BC7F0) - returns roster base ptr")
print("="*80)
for i in range(80):
    off = 0x0AC8F0 + i*2
    if off >= len(data)-1: break
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  0x{off:06X} [{off+BASE:08X}]  {w:04X}  {decode(w, off)}")

# 2. Function 0x06D214 more context - look at area with "mov #35" references
print(f"\n{'='*80}")
print("FUNCTION 0x06D214 around mov #35 refs (0x06D330-0x06D380)")
print("="*80)
for i in range(50):
    off = 0x06D330 + i*2
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  0x{off:06X} [{off+BASE:08X}]  {w:04X}  {decode(w, off)}")

# 3. Look at the literal at 0x0ACA54 reference (0x8C35B058)
print(f"\n{'='*80}")
print("DATA at 0x8C35B058 - referenced by 0x0AC994")
print("="*80)
print("This is a RAM address - checking for ROM data at corresponding offset")
# 0x8C35B058 is in RAM, not ROM. Can't read it statically.
# But let's look at initialization code that writes to this area.

# 4. Search for the initialization of the time-release data
# Look for the function that writes to 0x8C35BD54
print(f"\n{'='*80}")
print("FUNCTION at 0x0AC200 (near 0x8C35BD54/0x8C35BD58 refs)")
print("="*80)
for i in range(80):
    off = 0x0AC200 + i*2
    if off >= len(data)-1: break
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  0x{off:06X} [{off+BASE:08X}]  {w:04X}  {decode(w, off)}")

# 5. Check the ALTERNATIVE approach: look at what data 0x06D214's output buffer contains
# The key is SP+44 in 0x070F90 which equals output_buffer+4
# The output buffer is filled by 0x06D214 which reads from roster entry data
# Let me look at 0x06D214 more carefully to see what goes to output+4

print(f"\n{'='*80}")
print("FUNCTION 0x06D214: Full (0x06D214 - 0x06D580)")
print("="*80)
# Find the end of the function (rts)
end = 0x06D214
for i in range(0x06D214, 0x06D600, 2):
    w = struct.unpack_from("<H", data, i)[0]
    if w == 0x000B:  # rts
        end = i + 4  # include rts + delay slot
        # Don't break - there might be multiple return points
count_instr = 0
for off in range(0x06D214, 0x06D580, 2):
    w = struct.unpack_from("<H", data, off)[0]
    mark = ""
    if w & 0xFF00 == 0xE000 and (w & 0xFF) == 35: mark = " <<<< MOV #35"
    if w & 0xFF00 == 0xE100 and (w & 0xFF) == 35: mark = " <<<< MOV #35"
    if w & 0xFF00 == 0xE000 and (w & 0xFF) == 42: mark = " <<<< MOV #42"
    if off == 0x06D23A: mark = " <<<< COUNT READ"
    if off == 0x06D244: mark = " <<<< COUNT CHECK"
    print(f"  0x{off:06X}  {w:04X}  {decode(w, off)}{mark}")
    count_instr += 1
    if count_instr > 250:
        print("  ... (truncated)")
        break
