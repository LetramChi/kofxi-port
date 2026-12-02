#!/usr/bin/env python3
"""Quick test: roundtrip repack vs original MPR data."""
import g1rom_fs
import hashlib
import struct

# Build MPR data from decrypted files
mpr = g1rom_fs.build_mpr_data_from_decrypted('decrypted')
print(f'MPR size: {len(mpr):,} bytes ({len(mpr)//(1024*1024)} MB)')

# Parse filesystem
fs = g1rom_fs.parse_filesystem(mpr)
print(f'Entries: {fs.entry_count}, Files: {len([e for e in fs.entries if not e.is_dir and e.name])}')

# Repack (sin modificaciones = roundtrip)
repacked = g1rom_fs.repack('fs_extracted', fs)
print(f'Repacked size: {len(repacked):,} bytes')

# Fast comparison using chunks
if repacked == mpr:
    print('PERFECTO: Roundtrip byte-identical!')
else:
    CHUNK = 0x800  # compare in sector-sized chunks
    min_len = min(len(repacked), len(mpr))
    diff_chunks = []
    for off in range(0, min_len, CHUNK):
        end = min(off + CHUNK, min_len)
        if mpr[off:end] != repacked[off:end]:
            diff_chunks.append(off)

    # Count exact bytes in diff chunks
    total_diff_bytes = 0
    for off in diff_chunks:
        end = min(off + CHUNK, min_len)
        for i in range(off, end):
            if mpr[i] != repacked[i]:
                total_diff_bytes += 1

    print(f'Diferencias: {total_diff_bytes:,} bytes en {len(diff_chunks)} sectores')
    if diff_chunks:
        print(f'Primer sector con diffs: 0x{diff_chunks[0]:08X}')
        print(f'Último sector con diffs: 0x{diff_chunks[-1]:08X}')

        for off in diff_chunks[:15]:
            end = min(off + CHUNK, min_len)
            # Find first diff byte in chunk
            for i in range(off, end):
                if mpr[i] != repacked[i]:
                    first = i
                    break
            show = min(16, end - first)
            print(f'  0x{first:08X}:')
            print(f'    Orig: {mpr[first:first+show].hex()}')
            print(f'    Rpck: {repacked[first:first+show].hex()}')
        if len(diff_chunks) > 15:
            print(f'  ... y {len(diff_chunks) - 15} sectores más')
