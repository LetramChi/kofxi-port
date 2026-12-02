#!/usr/bin/env python3
"""Find callers of 0x070F90 and examine the character select grid structure.
Also examine key data tables and function 0x8C07D114."""
import struct

DEC = "decrypted/ax3201p01.fmem1.dec"
BASE = 0x8C00FF00

with open(DEC, "rb") as f:
    data = f.read()

print("="*80)
print("1. SEARCHING FOR CALLERS OF 0x070F90 (SH4: 0x8C080E90)")
print("="*80)

target_file = 0x070F90
callers = []
for off in range(0, len(data)-2, 2):
    w = struct.unpack_from("<H", data, off)[0]
    hi = (w >> 12) & 0xF
    if hi == 0xB:  # BSR
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        dest = off + 4 + d*2
        if dest == target_file:
            callers.append(off)
    elif hi == 0xD:  # mov.l for indirect call
        pass  # too complex for static analysis

for c in callers:
    print(f"  BSR at 0x{c:06X} [SH4: 0x{c+BASE:08X}]")

# Also search for indirect calls via registers loading 0x8C080E90
target_sh4 = target_file + BASE
print(f"\n  Searching for literal 0x{target_sh4:08X} in literal pools...")
for off in range(0, len(data)-4, 4):
    val = struct.unpack_from("<I", data, off)[0]
    if val == target_sh4:
        print(f"  Found at 0x{off:06X}")

print(f"\n{'='*80}")
print("2. DATA TABLE at 0x101074 (SH4: 0x8C110F74) - copied by caller")
print(f"{'='*80}")
for i in range(12):  # 12 bytes = 6 words
    off = 0x101074 + i * 2
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  [{off:06X}] word[{i}] = 0x{w:04X} ({w})")

print(f"\n{'='*80}")
print("3. DATA TABLE at 0x11A660 (SH4: 0x8C12A560) - PS char definitions")
print(f"{'='*80}")
for i in range(30):  # first 30 words
    off = 0x11A660 + i * 2
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  [{off:06X}] word[{i:2d}] = 0x{w:04X} ({w})")

print(f"\n{'='*80}")
print("4. DATA TABLE at 0x101080 (SH4: 0x8C110F80) - char index lookup")
print(f"{'='*80}")
for i in range(60):  # first 60 bytes
    off = 0x101080 + i
    b = data[off]
    if i % 12 == 0: print(f"  [{off:06X}]", end="")
    print(f" {b:3d}", end="")
    if i % 12 == 11: print()
print()

print(f"\n{'='*80}")
print("5. FUNCTION 0x06D214 (SH4: 0x8C07D114) - first 50 instructions")
print(f"{'='*80}")
# Quick decode of this function
def quick_decode(w, pc):
    hi = (w >> 12) & 0xF
    if w == 0x0009: return "nop"
    if w == 0x000B: return "rts"
    if hi == 0xE:
        n = (w >> 8) & 0xF; imm = w & 0xFF
        if imm > 127: imm -= 256
        return f"mov #{imm}, R{n}"
    if hi == 0xA:
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        return f"bra 0x{pc+4+d*2:06X}"
    if hi == 0xB:
        d = w & 0xFFF
        if d > 0x7FF: d -= 0x1000
        return f"bsr 0x{pc+4+d*2:06X}"
    if hi == 0x8:
        sub = (w >> 8) & 0xF
        d = w & 0xFF
        if d > 127: d -= 256
        if sub == 0x9: return f"bt 0x{pc+4+d*2:06X}"
        if sub == 0xB: return f"bf 0x{pc+4+d*2:06X}"
        if sub == 0xD: return f"bt/s 0x{pc+4+d*2:06X}"
        if sub == 0xF: return f"bf/s 0x{pc+4+d*2:06X}"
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
    if hi == 0x4:
        n = (w >> 8) & 0xF; sub = w & 0xFF
        if sub == 0x0B: return f"jsr @R{n}"
        if sub == 0x22: return f"sts.l PR, @-R{n}"
        if sub == 0x26: return f"lds.l @R{n}+, PR"
    if hi == 0x7:
        n = (w >> 8) & 0xF; imm = w & 0xFF
        if imm > 127: imm -= 256
        return f"add #{imm}, R{n}"
    if hi == 0x6:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 3: return f"mov R{m}, R{n}"
        if sub == 2: return f"mov.l @R{m}, R{n}"
        if sub == 0xD: return f"extu.w R{m}, R{n}"
    if hi == 0x3:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        ops = {0:'cmp/eq',2:'cmp/hs',3:'cmp/ge',6:'cmp/hi',7:'cmp/gt',8:'sub',0xC:'add'}
        if sub in ops: return f"{ops[sub]} R{m}, R{n}"
    if hi == 0x2:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 8: return f"tst R{m}, R{n}"
    if hi == 0x1:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l R{m}, @(0x{d*4:X},R{n})"
    if hi == 0x5:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l @(0x{d*4:X},R{m}), R{n}"
    return f".word 0x{w:04X}"

for i in range(80):
    off = 0x06D214 + i*2
    w = struct.unpack_from("<H", data, off)[0]
    mark = ""
    print(f"  0x{off:06X} [{off+BASE:08X}]  {w:04X}  {quick_decode(w, off)}{mark}")

print(f"\n{'='*80}")
print("6. SEARCHING FOR CONSTANT 35 (0x23) in character select area")
print(f"{'='*80}")
# Search for mov #35 (E223) in the character select code area
for off in range(0x06C000, 0x072000, 2):
    w = struct.unpack_from("<H", data, off)[0]
    if w == 0xE223:  # mov #35, R2
        print(f"  mov #35, R2 at 0x{off:06X}")
    if w == 0xE123:  # mov #35, R1
        print(f"  mov #35, R1 at 0x{off:06X}")
    if w == 0xE023:  # mov #35, R0
        print(f"  mov #35, R0 at 0x{off:06X}")
    if w == 0xE323:  # mov #35, R3
        print(f"  mov #35, R3 at 0x{off:06X}")

print(f"\n{'='*80}")
print("7. SEARCHING FOR 'mov #47' and 'mov #40' and 'mov #42' near charselect")
print(f"{'='*80}")
for val in [40, 42, 44, 45, 47]:
    imm = val & 0xFF
    for off in range(0x06C000, 0x072000, 2):
        w = struct.unpack_from("<H", data, off)[0]
        for r in range(8):
            if w == (0xE000 | (r << 8) | imm):
                print(f"  mov #{val}, R{r} at 0x{off:06X}")
