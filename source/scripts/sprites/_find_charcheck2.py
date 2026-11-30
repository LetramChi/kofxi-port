#!/usr/bin/env python3
"""Search for SRAM base refs, PS flag table, and character unlock value comparisons."""
import struct

EXE_PATH = 'decrypted/ax3201p01.fmem1.dec.bak'
with open(EXE_PATH, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00
PROG_SIZE = 0x122820

def u16(off): return struct.unpack_from('<H', exe, off)[0]
def u32(off): return struct.unpack_from('<I', exe, off)[0]

# Part 1: Search for SRAM base addresses 0x8C1790xx in literal pools
print("=== Part 1: All literal pool values near SRAM base ===")
for off in range(0, PROG_SIZE, 4):
    val = u32(off)
    if 0x8C179000 <= val <= 0x8C179FFF:
        nvmem = val - 0x8C179000
        print(f"  0x{off:06X}: 0x{val:08X}  (NVMEM base + 0x{nvmem:03X})")

# Part 2: Read the debug PS flag variable table at 0x04D270
print("\n=== Part 2: Debug PS flag table entries near 0x04D270 ===")
# Each debug menu variable entry in previous analysis was ~12 bytes?
# Let's just hex dump the area
print("  Hex dump of 0x04D270-0x04D310:")
for off in range(0x04D270, 0x04D310, 16):
    hexstr = ' '.join(f'{exe[off+i]:02X}' for i in range(min(16, len(exe)-off)))
    ascii_str = ''.join(chr(exe[off+i]) if 32 <= exe[off+i] < 127 else '.' for i in range(min(16, len(exe)-off)))
    print(f"  0x{off:06X}: {hexstr}  {ascii_str}")

# Part 3: Search for the debug PS flag default values at 0x1171D8-0x117248
print("\n=== Part 3: Data at debug PS flag area 0x1171D8-0x117250 ===")
for off in range(0x1171D8, 0x117250, 16):
    hexstr = ' '.join(f'{exe[off+i]:02X}' for i in range(min(16, len(exe)-off)))
    print(f"  0x{off:06X}: {hexstr}")
# What values are there? (as 32-bit words)
print("  As 32-bit words:")
for off in range(0x1171D8, 0x117250, 4):
    val = u32(off)
    print(f"  0x{off:06X}: 0x{val:08X}")

# Part 4: Search for literal pools referencing 0x8C1171D8-0x8C117248 range
print("\n=== Part 4: References to debug PS flag area in literal pools ===")
for flag_offset in range(0x1171D8, 0x117250, 4):
    addr = flag_offset + BASE
    packed = struct.pack('<I', addr)
    pos = 0
    while pos < PROG_SIZE:
        idx = exe.find(packed, pos, PROG_SIZE)
        if idx == -1:
            break
        if idx % 2 == 0:
            print(f"  Addr 0x{addr:08X} (file 0x{flag_offset:06X}) referenced at 0x{idx:06X}")
        pos = idx + 1

# Part 5: Search for literal pool with SH-4 addresses to SRAM character area
# The SRAM might use addresses 0x0020xxxx (Atomiswave BRAM) instead of 0x8C17xxxx
# Or the base could be loaded from a different area
# Let's also search for values that could be NVMEM area base addresses
print("\n=== Part 5: RAM addresses 0x8C2140xx-0x8C2142xx range ===")
# From Cluster 150 caller: 0x8C21408C
# This might be a character-related RAM structure
for off in range(0, PROG_SIZE, 4):
    val = u32(off)  
    if 0x8C214000 <= val <= 0x8C2142FF:
        print(f"  0x{off:06X}: 0x{val:08X}")

# Part 6: Look at where the game reads from BRAM (backup RAM/NVMEM)
# Atomiswave BRAM is typically at 0x00200000 in SH-4 address space
# Let's search for that base address
print("\n=== Part 6: References to 0x00200000 (BRAM base) ===")
bram_packed = struct.pack('<I', 0x00200000)
pos = 0
while pos < PROG_SIZE:
    idx = exe.find(bram_packed, pos, PROG_SIZE)
    if idx == -1:
        break
    if idx % 4 == 0:
        print(f"  Found at 0x{idx:06X}")
    pos = idx + 1

# Alternative BRAM addresses
for bram_base in [0xA0200000, 0x8C200000, 0x0C200000, 0x00C00000]:
    packed = struct.pack('<I', bram_base)
    pos = 0
    while pos < PROG_SIZE:
        idx = exe.find(packed, pos, PROG_SIZE)
        if idx == -1:
            break
        if idx % 4 == 0:
            print(f"  BRAM base 0x{bram_base:08X} found at 0x{idx:06X}")
        pos = idx + 1

# Part 7: cmp/eq #2 in ENTIRE executable (where game checks unlock state)
print("\n=== Part 7: cmp/eq #2, R0 (0x8802) in game code ===")
count = 0
for off in range(0, PROG_SIZE, 2):
    w = u16(off)
    if w == 0x8802:  # cmp/eq #2, R0
        count += 1
if count < 100:
    for off in range(0, PROG_SIZE, 2):
        w = u16(off)
        if w == 0x8802:
            # Check what follows (bt/bf)
            w_next = u16(off + 2) if off + 2 < PROG_SIZE else 0
            branch = ""
            if (w_next >> 8) == 0x89:
                d = w_next & 0xFF
                if d & 0x80: d -= 256
                branch = f"bt 0x{off+6+d*2:06X}"
            elif (w_next >> 8) == 0x8B:
                d = w_next & 0xFF
                if d & 0x80: d -= 256
                branch = f"bf 0x{off+6+d*2:06X}"
            print(f"  0x{off:06X}: cmp/eq #2,R0  →  {branch}")
else:
    print(f"  Too many results ({count}). Filtering by context...")
    # Only show ones in interesting areas
    for off in range(0x04C000, 0x080000, 2):
        w = u16(off)
        if w == 0x8802:
            w_next = u16(off + 2) if off + 2 < PROG_SIZE else 0
            branch = ""
            if (w_next >> 8) in [0x89, 0x8B, 0x8D, 0x8F]:
                d = w_next & 0xFF
                if d & 0x80: d -= 256
                target = off + 6 + d * 2
                typ = {0x89: "bt", 0x8B: "bf", 0x8D: "bt/s", 0x8F: "bf/s"}[w_next >> 8]
                branch = f"{typ} 0x{target:06X}"
            print(f"  0x{off:06X}: cmp/eq #2,R0  →  {branch}")

# Part 8: Look specifically near the character select code
# The Cluster 150 function is at 0x0712F8 and converts bitmask to char index
# The char availability would be checked nearby or called from the same area
# Let's search for all function prologs in 0x070000-0x075000 
print("\n=== Part 8: Functions in char select area (0x070000-0x075000) ===")
for off in range(0x070000, 0x075000, 2):
    w = u16(off)
    if (w & 0xF0FF) == 0x4022:  # sts.l PR,@-R15
        print(f"  0x{off:06X}: function prolog (sts.l PR,@-R{(w>>8)&0xF})")
