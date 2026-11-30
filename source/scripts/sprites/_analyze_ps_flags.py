#!/usr/bin/env python3
"""Trace PS character debug flags and their variable storage in the executable."""
import struct

EXE = 'rom_samples/ejecutable/ax3201p01.fmem1.dec_original'
with open(EXE, 'rb') as f:
    exe = f.read()

BASE = 0x8C00FF00

def sh4_to_file(addr):
    return addr - BASE

def file_to_sh4(off):
    return off + BASE

def read_string(off, max_len=32):
    end = off
    while end < len(exe) and end < off + max_len and exe[end] != 0:
        end += 1
    return exe[off:end].decode('ascii', errors='replace')

# The debug menu table at 0x04D274 has (variable_ptr, string_ptr) pairs
# Let me dump a larger range to see all PS character entries
print("=== Debug menu variable/string pair table ===")
print("(Based on refs found around 0x04D274)")

# Let me find the table boundaries by scanning for the pattern
# Each entry is 8 bytes: [variable_ptr(4)] [string_ptr(4)]
# String pointers should be in 0x8C10xxxx range (file 0x0Fxxxx - 0x10xxxx)

# Start scanning from before the MUTEKI entry
table_start = 0x04D260  # Before MUTEKI
table_end = 0x04D550     # Past PS SAME

for off in range(table_start, table_end, 8):
    var_ptr = struct.unpack_from('<I', exe, off)[0]
    str_ptr = struct.unpack_from('<I', exe, off + 4)[0]
    
    if (str_ptr >> 24) != 0x8C or (var_ptr >> 24) != 0x8C:
        continue
    
    str_off = sh4_to_file(str_ptr)
    var_off = sh4_to_file(var_ptr)
    
    if 0 <= str_off < len(exe) and 0 <= var_off < len(exe):
        s = read_string(str_off)
        # Read current default value at variable location (u32)
        var_val = struct.unpack_from('<I', exe, var_off)[0]
        hex_var = ' '.join(f'{b:02X}' for b in exe[var_off:var_off+8])
        print(f"  0x{off:06X}: var=0x{var_off:06X}(={var_val:3d})  str=0x{str_off:06X} {s!r}")

# Now let's specifically look at the PS character variables
print(f"\n=== PS Character flag defaults ===")
ps_chars = ["PS GAI", "PS HAYATE", "PS ADELHIDE", "PS SILBER", "PS JAZU", 
            "PS SHION", "PS MAGAKI", "PS SAME"]

# Find the PS entries by scanning for their string pointers
for ps_name in ps_chars:
    # Find the string offset
    bs = ps_name.encode('ascii')
    str_pos = exe.find(bs)
    if str_pos < 0:
        print(f"  {ps_name}: string not found")
        continue
    
    str_sh4 = file_to_sh4(str_pos)
    str_pat = struct.pack('<I', str_sh4)
    
    # Find the table entry that references this string
    pos = 0
    while True:
        pos = exe.find(str_pat, pos)
        if pos < 0:
            break
        # The string ptr should be at offset+4 in the table entry
        # And the variable ptr at offset
        if pos >= 4:
            var_ptr = struct.unpack_from('<I', exe, pos - 4)[0]
            if (var_ptr >> 24) == 0x8C:
                var_off = sh4_to_file(var_ptr)
                if 0 <= var_off < len(exe):
                    var_val = struct.unpack_from('<I', exe, var_off)[0]
                    hex_var = ' '.join(f'{b:02X}' for b in exe[var_off:var_off+16])
                    print(f"  {ps_name:15s}: table@0x{pos-4:06X}  var@0x{var_off:06X}  default={var_val}")
                    print(f"    var data: {hex_var}")
        pos += 1

# Now let's look at the SXA_MVSPINFO code more carefully
print(f"\n=== SXA_MVSPINFO code analysis ===")

mvsp_sh4 = file_to_sh4(0x1053F8)
mvsp_pat = struct.pack('<I', mvsp_sh4)

pos = 0
refs = []
while True:
    pos = exe.find(mvsp_pat, pos)
    if pos < 0:
        break
    refs.append(pos)
    pos += 1

for ref in refs:
    print(f"\n  --- Literal pool entry at 0x{ref:06X} ---")
    # Dump surrounding code (256 bytes before, 128 after)
    dump_start = max(0, ref - 256)
    dump_end = min(len(exe), ref + 128)
    
    # Show the literal pool area and try to identify other constants
    lp_start = ref - (ref % 4)  # align to 4
    for lp_off in range(max(0, lp_start - 32), min(len(exe), lp_start + 32), 4):
        val = struct.unpack_from('<I', exe, lp_off)[0]
        if (val >> 24) == 0x8C:
            target = sh4_to_file(val)
            if 0 <= target < len(exe):
                s = read_string(target, 20)
                if any(c.isalpha() for c in s):
                    print(f"    LP 0x{lp_off:06X}: 0x{val:08X} → file 0x{target:06X} → {s!r}")
                else:
                    print(f"    LP 0x{lp_off:06X}: 0x{val:08X} → file 0x{target:06X}")
            else:
                print(f"    LP 0x{lp_off:06X}: 0x{val:08X} (SH4 ptr, out of range)")
        else:
            if val != 0:
                print(f"    LP 0x{lp_off:06X}: 0x{val:08X}")

# Now let's look at the SXABOOK structure
print(f"\n=== SXABOOK data (0x105BF4+) ===")
for off in range(0x105BF4, 0x105C80, 16):
    chunk = exe[off:off+16]
    hex_s = ' '.join(f'{b:02X}' for b in chunk)
    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
    # Decode pointers
    ptrs = []
    for i in range(0, min(16, len(chunk)), 4):
        if i + 4 <= len(chunk):
            val = struct.unpack_from('<I', chunk, i)[0]
            if (val >> 24) == 0x8C:
                target = sh4_to_file(val)
                if 0 <= target < len(exe):
                    s = read_string(target, 16)
                    ptrs.append(f"→{s!r}")
    ptr_str = '  '.join(ptrs) if ptrs else ''
    print(f"  0x{off:06X}: {hex_s}  {asc}  {ptr_str}")

# Look for what functions reference SXA_MVSPINFO
# The data at 0x1228C0 has:
# 01 01 01 01 F4 5A 11 8C [00...] [5 function ptrs] [00...]
# Then at 0x122900: D0 D0 05 8C
# Let me look at all these function targets

print(f"\n=== Function pointers in init table ===")
func_ptrs = [
    (0x1228C4, "SXABOOK ptr"),
    (0x1228D0, "func1"),
    (0x1228D4, "func2"),
    (0x1228D8, "func3"),
    (0x1228DC, "func4"),
    (0x1228E0, "func5"),
    (0x122900, "other_ptr"),
]

for off, name in func_ptrs:
    val = struct.unpack_from('<I', exe, off)[0]
    target = sh4_to_file(val)
    if 0 <= target < len(exe):
        # Show first 32 bytes at target
        chunk = exe[target:target+32]
        hex_s = ' '.join(f'{b:02X}' for b in chunk)
        asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
        print(f"  {name} at 0x{off:06X}: 0x{val:08X} → file 0x{target:06X}")
        print(f"    {hex_s}")
        print(f"    {asc}")

# Now look at the Time Release related code
# Search for references to the release type strings
print(f"\n=== Time Release TYPE string references ===")
for type_off in [0x0FFFD8, 0x0FFFE0, 0x0FFFE8, 0x0FFFF0, 0x0FFFF8, 0x100000]:
    sh4 = file_to_sh4(type_off)
    pat = struct.pack('<I', sh4)
    pos = 0
    while True:
        pos = exe.find(pat, pos)
        if pos < 0:
            break
        s = read_string(type_off)
        ctx = exe[max(0, pos-8):min(len(exe), pos+12)]
        hex_s = ' '.join(f'{b:02X}' for b in ctx)
        print(f"  {s!r:12s} (0x{type_off:06X}): ref at 0x{pos:06X}: {hex_s}")
        pos += 1

# Search for release type variable
# The Time Release menu at 0x0FFFB8 "RELEASE TYPE :" is a setting
# Its value should be stored somewhere as 0-5 (matching TYPE 0-5)
# Let's find the string ref and then the variable
release_type_sh4 = file_to_sh4(0x0FFFB8)
release_type_pat = struct.pack('<I', release_type_sh4)
pos = 0
print(f"\n=== RELEASE TYPE string refs ===")
while True:
    pos = exe.find(release_type_pat, pos)
    if pos < 0:
        break
    # Show wide context
    ctx = exe[max(0, pos-16):min(len(exe), pos+16)]
    hex_s = ' '.join(f'{b:02X}' for b in ctx)
    print(f"  0x{pos:06X}: {hex_s}")
    # Check for variable ptr before/after
    for delta in [-8, -4, 4, 8]:
        nearby = pos + delta
        if 0 <= nearby < len(exe) - 4:
            val = struct.unpack_from('<I', exe, nearby)[0]
            if (val >> 24) == 0x8C:
                target = sh4_to_file(val)
                if 0 <= target < len(exe):
                    print(f"    @+{delta}: 0x{val:08X} → file 0x{target:06X}")
    pos += 1
