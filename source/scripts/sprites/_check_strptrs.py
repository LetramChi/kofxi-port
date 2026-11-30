#!/usr/bin/env python3
"""Check string data offsets from value records."""
import struct

exe = open('rom_samples/ejecutable/ax3201p01.fmem1.dec_original', 'rb').read()
BASE = 0x8C00FF00

def s2f(a): return a - BASE
def u32(off): return struct.unpack_from('<I', exe, off)[0]

items = [
    ('P1_PLAY_TIME',     0x0FF618, 5),
    ('P1_HOW_TO_PLAY',   0x0FF66C, 2),
    ('P1_DIFFICULTY',    0x0FF690, 9),
    ('P1_VERSUS_LIMIT',  0x0FF714, 4),
    ('P1_CONTINUE',      0x0FF758, 2),
    ('P1_CONT_SERVICE',  0x0FF77C, 2),
    ('P1_BLOOD',         0x0FF7A0, 2),
    ('P2_FLASH',         0x0FF858, 2),
    ('P2_VS_MODE',       0x0FF87C, 2),
    ('P2_BGM_VOLUME',    0x0FF8A0, 4),
    ('P2_SE_VOLUME',     0x0FF8E4, 4),
    ('BS_A',             0x0FF99C, 5),
    ('BS_B',             0x0FF9F0, 5),
    ('BS_C',             0x0FFA44, 5),
    ('BS_D',             0x0FFA98, 5),
    ('BS_E',             0x0FFAEC, 5),
    ('TR_RELEASE_TYPE',  0x0FFB84, 6),
]

# Also get page item str_ptrs
page_items = [
    ('P1_PAGE', 0x0FF574, 10),
    ('P2_PAGE', 0x0FF7C4, 9),
    ('BS_PAGE', 0x0FF928, 7),
    ('TR_PAGE', 0x0FFB40, 4),
]

print("=== PAGE ITEM str_ptrs ===")
for name, off, count in page_items:
    print(f"\n{name}:")
    for i in range(count):
        ptr = u32(off + i*16 + 12)
        fo = s2f(ptr)
        s = exe[fo:fo+32].split(b'\x00')[0].decode('ascii', 'replace')
        print(f"  [{i}] rec@0x{off + i*16:06X}  str@0x{fo:06X}  \"{s}\"")

print("\n=== VALUE str_ptrs ===")
for name, off, count in items:
    ptrs = []
    for i in range(count):
        ptr = u32(off + i*16 + 12)
        fo = s2f(ptr)
        s = exe[fo:fo+16].split(b'\x00')[0].decode('ascii', 'replace')
        ptrs.append(f'0x{fo:06X}="{s}"')
    print(f"{name:20s}: {' | '.join(ptrs)}")
