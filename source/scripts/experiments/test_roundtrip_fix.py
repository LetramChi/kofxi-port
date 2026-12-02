#!/usr/bin/env python3
"""Test roundtrip: repack fixed extraction, re-parse, re-extract, compare files."""
import g1rom_fs
import os

# Build sequential buffer
mpr_data = g1rom_fs.build_mpr_data_from_decrypted('decrypted', verbose=False)
fs = g1rom_fs.parse_filesystem(mpr_data, verbose=False)
print(f'Original buffer: {len(mpr_data):,} bytes ({len(mpr_data)//(1024*1024)} MB)')

# Repack from fixed extraction
repacked = g1rom_fs.repack('fs_extracted_fixed', fs)
print(f'Repacked buffer: {len(repacked):,} bytes ({len(repacked)//(1024*1024)} MB)')

# Re-parse the repacked buffer
fs2 = g1rom_fs.parse_filesystem(repacked, verbose=False)
print(f'Re-parsed filesystem: {fs2.entry_count} entries')

# Re-extract from repacked buffer to a temp dir
test_dir = 'fs_extracted_roundtrip'
count = g1rom_fs.extract_all(fs2, test_dir, verbose=False)
print(f'Re-extracted {count} files')

# Compare each file between original and roundtrip extractions 
src_dir = 'fs_extracted_fixed'
match = 0
mismatch = 0
for fname in sorted(os.listdir(src_dir)):
    if fname.startswith('_'):
        continue
    orig_path = os.path.join(src_dir, fname)
    rt_path = os.path.join(test_dir, fname)
    if not os.path.exists(rt_path):
        print(f'  MISSING in roundtrip: {fname}')
        mismatch += 1
        continue
    with open(orig_path, 'rb') as f:
        orig = f.read()
    with open(rt_path, 'rb') as f:
        rt = f.read()
    if orig == rt:
        match += 1
    else:
        mismatch += 1
        if mismatch <= 10:
            print(f'  CONTENT DIFF: {fname} (orig={len(orig)}, rt={len(rt)})')

print(f'\nRoundtrip file comparison: {match} match, {mismatch} mismatch out of {match+mismatch} files')
if mismatch == 0:
    print('ROUNDTRIP: ALL FILES MATCH PERFECTLY')
