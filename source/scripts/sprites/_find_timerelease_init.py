#!/usr/bin/env python3
"""Find the time-release initialization function that sets the roster count.
Search for writes to 0x8C35B1F8 and related data, and the function that
populates the roster with character entries.
Also search for the time-release counter read from NVRAM."""
import struct

DEC = "decrypted/ax3201p01.fmem1.dec"
BASE = 0x8C00FF00

with open(DEC, "rb") as f:
    data = f.read()

# 1. Search for literal 0x8C35B1F8 in the ROM
print("="*80)
print("1. SEARCHING for literal 0x8C35B1F8")
print("="*80)
for off in range(0, len(data)-4, 4):
    val = struct.unpack_from("<I", data, off)[0]
    if val == 0x8C35B1F8:
        print(f"  [{off:06X}] = 0x{val:08X}")

# Also search for nearby addresses
for target in [0x8C35B1F4, 0x8C35B1FC, 0x8C35B200, 0x8C35B218, 0x8C35B21C]:
    for off in range(0, len(data)-4, 4):
        val = struct.unpack_from("<I", data, off)[0]
        if val == target:
            print(f"  [{off:06X}] = 0x{val:08X}")

# 2. The big initialization function - likely at 0x0AC290
# or in the 0x0ABXXX-0x0ADXXX range
# Let me look for the function that populates the time-release RAM
print(f"\n{'='*80}")
print("2. SEARCHING for time-release init functions")
print("   Looking for functions that STORE to 0x8C35BD24-0x8C35BD58 area")
print("="*80)

# Find mov.l instructions that store TO these addresses
# Pattern: load address into Rn, then store via mov.l Rm, @Rn
# Look for functions that reference multiple 0x8C35BD?? addresses
for off in range(0x0ABF00, 0x0AD000, 2):
    w = struct.unpack_from("<H", data, off)[0]
    # Look for mov.l Rm, @Rn patterns (2nm2)
    if (w & 0xF00F) == 0x2002:
        n = (w >> 8) & 0xF
        m = (w >> 4) & 0xF
        # Check if this is storing to a register that was loaded with a 0x8C35BD?? address
        # We can't easily track register contents, but we can flag these stores

# Instead, let me look at function 0x0AC290 more deeply
print(f"\n{'='*80}")
print("3. FUNCTION 0x0AC290 - potential time-release init")
print("="*80)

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
        if sub == 0xC: return f"extu.b R{m}, R{n}"
    if hi == 0x2:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 2: return f"mov.l R{m}, @R{n}"
        if sub == 1: return f"mov.w R{m}, @R{n}"
        if sub == 0: return f"mov.b R{m}, @R{n}"
        if sub == 8: return f"tst R{m}, R{n}"
    if hi == 0x3:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        ops = {0:'cmp/eq',2:'cmp/hs',3:'cmp/ge',6:'cmp/hi',7:'cmp/gt',8:'sub',0xC:'add'}
        if sub in ops: return f"{ops[sub]} R{m}, R{n}"
    if hi == 0x1:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l R{m}, @(0x{d*4:X},R{n})"
    if hi == 0x5:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; d = w & 0xF
        return f"mov.l @(0x{d*4:X},R{m}), R{n}"
    if hi == 0x0:
        n = (w >> 8) & 0xF; m = (w >> 4) & 0xF; sub = w & 0xF
        if sub == 0xE: return f"mov.l @(R0,R{m}), R{n}"
        if sub == 0xA:
            f2 = (w >> 4) & 0xF
            if f2 == 1: return f"sts MACL, R{n}"
    if hi == 0xC:
        sub = (w >> 8) & 0xF; d = w & 0xFF
        if sub == 8: return f"tst #{d}, R0"
        if sub == 9: return f"and #{d}, R0"
    return f".word 0x{w:04X}"

for i in range(120):
    off = 0x0AC290 + i*2
    if off >= len(data)-1: break
    w = struct.unpack_from("<H", data, off)[0]
    mark = ""
    # Check if literal references are to 0x8C35BD?? addresses
    if (w >> 12) == 0xD:
        d = w & 0xFF
        addr = (off & ~3) + 4 + d*4
        if addr+4 <= len(data):
            val = struct.unpack_from("<I", data, addr)[0]
            if 0x8C35BD00 <= val <= 0x8C35BE00:
                mark = f" <<<< TIME-RELEASE DATA"
    print(f"  0x{off:06X} [{off+BASE:08X}]  {w:04X}  {decode(w, off)}{mark}")

# 4. Search the entire ROM for literal 0x8C35B1F8
print(f"\n{'='*80}")
print("4. ALL references to 0x8C35B1F8 and 0x8C35B21C in ROM literal pools")
print("="*80)
for target_name, target_val in [("0x8C35B1F8", 0x8C35B1F8), ("0x8C35B21C", 0x8C35B21C)]:
    count = 0
    for off in range(0, len(data)-4, 4):
        val = struct.unpack_from("<I", data, off)[0]
        if val == target_val:
            print(f"  [{off:06X}] = {target_name}")
            count += 1
    if count == 0:
        print(f"  [NOT FOUND] {target_name}")

# 5. Look at the key 0x8C35B058 table (cursor→index mapping)
# Find ALL references
print(f"\n{'='*80}")
print("5. ALL references to 0x8C35B058 in ROM")  
print("="*80)
for off in range(0, len(data)-4, 4):
    val = struct.unpack_from("<I", data, off)[0]
    if val == 0x8C35B058:
        print(f"  [{off:06X}] = 0x8C35B058")

# 6. Alternative approach: find the function that SETS the word that becomes 
# the roster count. The roster count is stored at data_ptr + section_offset.
# The function 0x0ACF94 computes: sub_func() → base_ptr, then base_ptr[section*2] → offset,
# then returns base_ptr + offset. The DATA at base_ptr is populated during init.
# The count word is at *(base_ptr + offset) = first word of section data.
# Someone must build this section data including the count.
print(f"\n{'='*80}")
print("6. APPROACH: Find the time-release counter variable")
print("   Searching for 0x8C35BE8C (referenced at 0x071968)")
print("="*80)
# This was found earlier: [071968] = 0x8C35BE8C
# Let me look at the function around 0x071960
for i in range(40):
    off = 0x071900 + i*2
    w = struct.unpack_from("<H", data, off)[0]
    print(f"  0x{off:06X}  {w:04X}  {decode(w, off)}")
