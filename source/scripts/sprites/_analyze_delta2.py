#!/usr/bin/env python3
"""Deep investigation: understand tile ref semantics for 0x0A format."""
import struct
from pal_uni_parser import load_character, render_sprite, get_tile_refs, decode_tile_8x8
from PIL import Image
import numpy as np

ash = load_character('fs_extracted/0003_0000.PAL', 'fs_extracted/0004_0000.UNI', 0x00)
uni = ash.uni_file
s22 = uni.sections[22]

# Key question: For fmt=0x0A (byte refs), are the byte values:
# 1) Direct tile indices into s22 data?
# 2) Indices relative to a base offset?
# 3) Something else?

# TD6 has flags=0x100. Let's check if that's related.
# TD2 also has 0x0A format with flags=0x0

td0 = uni.tile_descriptors[0]  # base: tiles 1..64
td1 = uni.tile_descriptors[1]  # 0x0A flags=0x0
td2 = uni.tile_descriptors[2]  # 0x0A flags=0x0
td6 = uni.tile_descriptors[6]  # 0x0A flags=0x100

# TD0 tiles: [1,2,...,64]
# TD1 refs (0x0A bytes): [65,66,67,...] - these start right after TD0's tiles
# So 0x0A byte refs ARE direct tile indices

refs0 = get_tile_refs(td0)
refs1 = get_tile_refs(td1)
refs2 = get_tile_refs(td2)
refs6 = get_tile_refs(td6)

print(f"TD0 refs: {refs0[:5]}...{refs0[-3:]}")
print(f"TD1 refs: {refs1[:5]}...{refs1[-3:]}")
print(f"TD2 refs: {refs2[:5]}...{refs2[-3:]}")
print(f"TD6 refs: {refs6[:5]}...{refs6[-3:]}")

# TD2 refs contain value 2 — which is a tile from TD0!
# This is tile reuse: some tile positions get the same tiles as TD0
# But wait, TD6 refs also have values like 54, 56 (within TD0's range 1-64)
# And values like 118-176 (new tiles)

# So for 0x0A: byte refs are DIRECT tile indices, and they can reuse tiles
# from the base frame. The question is: why does tile 0 appear in TD25?

# TD25 is fmt=0x08 with u16 refs
td25 = uni.tile_descriptors[25]
refs25 = get_tile_refs(td25)
print(f"\nTD25 refs: {refs25[:10]}...{refs25[-3:]}")
print(f"  ref[0]={refs25[0]} -> tile 0 data:")
raw = s22.data[0:32]
print(f"  {raw.hex()}")
print(f"  All zeros: {raw == b'\\x00' * 32}")

# Tile 0 is all-zeros = fully transparent tile. This is intentional.
# The question is whether the PROBLEM with TD6/TD25/etc is actually
# about rendering, or whether it's about frame composition.

# Let me render TD1 (should look like a slightly different pose)
print("\n=== Rendering TDs to check visual quality ===")
for ti in [0, 1, 2, 3, 4, 5, 6]:
    td = uni.tile_descriptors[ti]
    img = render_sprite(td, s22.data, ash.pal_file.palettes[0])
    if img:
        img.save(f'/tmp/kofxi_test/ash_td{ti}_v2.png')
        print(f'TD[{ti}]: {img.width}x{img.height} saved')

# Now let's check TD6 more carefully.
# flags=0x100 = 256. Is this significant?
# For fmt=0x0A: 
#   header = 8 + wu * 2 bytes
#   tile_refs = N bytes (each byte is a tile index)
# BUT byte refs can only address tiles 0-255!
# TD6 has max ref = 176, so it's fine.
# But what about flags=0x100?

# Theory: maybe flags has different meaning per format
# For fmt=0x01: flags = base tile index (verified)
# For fmt=0x08/0x0A: flags = ??? 
# Perhaps flags encodes X/Y flip or position offset?

# Check flags values for all TDs with fmt=0x0A
print("\n=== Flags for fmt=0x0A TDs (Ash) ===")
for td in uni.tile_descriptors:
    if td.format_byte1 == 0x0A:
        refs = get_tile_refs(td)
        print(f"  TD[{td.index:3d}] flags={td.flags:#010x} refs={len(refs)} range=[{min(refs) if refs else '-'},{max(refs) if refs else '-'}]")

# Check flags for fmt=0x08 TDs that fail
print("\n=== Flags for user-reported failing fmt=0x08 TDs ===")
for ti in [25, 40, 42, 43, 46, 49]:
    td = uni.tile_descriptors[ti]
    refs = get_tile_refs(td)
    print(f"  TD[{ti:3d}] flags={td.flags:#010x} refs={len(refs)} range=[{min(refs)},{max(refs)}]")
