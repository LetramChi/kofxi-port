#!/usr/bin/env python3
"""Verify the exact instruction bytes at patch locations."""
import struct

with open('rom_samples/ejecutable/ax3201p01.fmem1.dec_original', 'rb') as f:
    exe = f.read()

patches = {
    'Cluster 1': [
        (0x06B0B6, 0xC801, 0x06B0B8, 0x8902, 'GAI'),
        (0x06B0C2, 0xC802, 0x06B0C4, 0x8902, 'HAYATE'),
        (0x06B0CE, 0xC804, 0x06B0D0, 0x8902, 'ADELHIDE'),
        (0x06B0DA, 0xC808, 0x06B0DC, 0x8902, 'SILBER'),
        (0x06B0E6, 0xC810, 0x06B0E8, 0x8903, 'JAZU'),
        (0x06B0F4, 0xC820, 0x06B0F6, 0x8903, 'SHION'),
        (0x06B102, 0xC840, 0x06B104, 0x890C, 'MAGAKI'),
        (0x06B122, 0xC880, 0x06B124, 0x8903, 'SAME'),
    ],
    'Cluster 2': [
        (0x06C786, 0xC801, 0x06C788, 0x8902, 'GAI'),
        (0x06C792, 0xC802, 0x06C794, 0x8902, 'HAYATE'),
        (0x06C79E, 0xC804, 0x06C7A0, 0x8902, 'ADELHIDE'),
        (0x06C7AA, 0xC808, 0x06C7AC, 0x8902, 'SILBER'),
        (0x06C7B6, 0xC810, 0x06C7B8, 0x8903, 'JAZU'),
        (0x06C7C4, 0xC820, 0x06C7C6, 0x8903, 'SHION'),
        (0x06C7D2, 0xC840, 0x06C7D4, 0x890C, 'MAGAKI'),
        (0x06C7F2, 0xC880, 0x06C7F4, 0x8903, 'SAME'),
    ],
}

for cluster_name, entries in patches.items():
    print(f'=== {cluster_name} ===')
    all_ok = True
    for tst_off, exp_tst, bt_off, exp_bt, name in entries:
        actual_tst = struct.unpack_from('<H', exe, tst_off)[0]
        actual_bt = struct.unpack_from('<H', exe, bt_off)[0]
        ok = actual_tst == exp_tst and actual_bt == exp_bt
        if not ok:
            all_ok = False
        status = 'OK' if ok else 'MISMATCH!'
        print(f'  {name:10s}: tst@0x{tst_off:06X}=0x{actual_tst:04X}(exp 0x{exp_tst:04X})'
              f' bt@0x{bt_off:06X}=0x{actual_bt:04X}(exp 0x{exp_bt:04X}) [{status}]')
    print(f'  All verified: {all_ok}\n')
