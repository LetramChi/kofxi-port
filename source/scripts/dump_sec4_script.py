import sys, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/src")
from pal_uni_parser import UNIFile

ASH_UNI = "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0004_0000.UNI"
data = open(ASH_UNI, "rb").read()
uni = UNIFile.parse(data)
sec4 = uni.sections[4].data

def sec4_script_offset(entry_idx):
    count = struct.unpack_from("<H", sec4, 0)[0]
    rel = struct.unpack_from("<H", sec4, 2 + entry_idx*2)[0]
    base = 2 + count*2
    return base + rel

ARG_BYTES = {0x01: 2, 0x15: 0, 0x10: 0, 0x29: 0, 0x28: 0, 0x5C: 0, 0x1A: 4, 0x1C: 6, 0x2C: 4}

for action, entry in [(98,70),(160,96)]:
    off = sec4_script_offset(entry)
    print(f"--- action={action} entry={entry} off={hex(off)} raw hex ---")
    print(sec4[off:off+64].hex(" "))
    pos = off
    for _ in range(30):
        opword = struct.unpack_from("<H", sec4, pos)[0]
        if (opword >> 8) != 0xA0:
            print(f"  {hex(pos)}: non-A0 word {hex(opword)} (misaligned or end)")
            break
        opcode = opword & 0xFF
        nargs = ARG_BYTES.get(opcode)
        if nargs is None:
            print(f"  {hex(pos)}: UNKNOWN opcode {hex(opcode)} (word={hex(opword)}) - stopping")
            break
        argbytes = sec4[pos+2:pos+2+nargs]
        print(f"  {hex(pos)}: opcode={hex(opcode)} args={argbytes.hex()}")
        pos += 2 + nargs
        if opcode == 0x5C:
            break
