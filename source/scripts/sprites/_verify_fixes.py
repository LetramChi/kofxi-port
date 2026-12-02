#!/usr/bin/env python3
"""Verify sprite rendering fixes against reference images."""
from pal_uni_parser import load_character, render_sprite
from PIL import Image
import numpy as np

# Ash
ash = load_character('fs_extracted/0003_0000.PAL', 'fs_extracted/0004_0000.UNI', 0x00)
uni = ash.uni_file
s22 = uni.sections[22]
pal0 = ash.pal_file.palettes[0]
td0 = uni.tile_descriptors[0]
img = render_sprite(td0, s22.data, pal0)
img.save('/tmp/kofxi_test/ash_fixed.png')
print(f'Ash TD[0]: {img.width}x{img.height}')

ref = Image.open('sprites ejemplos/Ash Crimson/Ash Crimson_0.png').convert('RGBA')
print(f'Ash ref: {ref.width}x{ref.height}')

a = np.array(img)
r = np.array(ref)
if a.shape == r.shape:
    exact = np.all(a == r, axis=2)
    total = a.shape[0] * a.shape[1]
    print(f'Exact pixel match: {exact.sum()}/{total} ({exact.sum()*100/total:.1f}%)')
    both_opaque = (a[:,:,3] > 0) & (r[:,:,3] > 0)
    if both_opaque.sum() > 0:
        rgb_match = np.all(a[:,:,:3][both_opaque] == r[:,:,:3][both_opaque], axis=1)
        print(f'RGB match (opaque): {rgb_match.sum()}/{both_opaque.sum()} ({rgb_match.sum()*100/both_opaque.sum():.1f}%)')
else:
    print(f'Shape mismatch: {a.shape} vs {r.shape}')

print()

# Athena
ath = load_character('fs_extracted/0009_0003.PAL', 'fs_extracted/0010_0003.UNI', 0x00)
td0a = ath.uni_file.tile_descriptors[0]
aimg = render_sprite(td0a, ath.uni_file.sections[22].data, ath.pal_file.palettes[0])
aimg.save('/tmp/kofxi_test/athena_fixed.png')
print(f'Athena TD[0]: {aimg.width}x{aimg.height}')

aref = Image.open('sprites ejemplos/Athena Asamiya/Athena Asamiya_0.png').convert('RGBA')
print(f'Athena ref: {aref.width}x{aref.height}')
aa = np.array(aimg)
ar = np.array(aref)
if aa.shape == ar.shape:
    exact = np.all(aa == ar, axis=2)
    total = aa.shape[0] * aa.shape[1]
    print(f'Exact pixel match: {exact.sum()}/{total} ({exact.sum()*100/total:.1f}%)')
    both_opaque = (aa[:,:,3] > 0) & (ar[:,:,3] > 0)
    if both_opaque.sum() > 0:
        rgb_match = np.all(aa[:,:,:3][both_opaque] == ar[:,:,:3][both_opaque], axis=1)
        print(f'RGB match (opaque): {rgb_match.sum()}/{both_opaque.sum()} ({rgb_match.sum()*100/both_opaque.sum():.1f}%)')
else:
    print(f'Shape mismatch: {aa.shape} vs {ar.shape}')
