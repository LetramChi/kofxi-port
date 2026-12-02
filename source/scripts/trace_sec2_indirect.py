#!/usr/bin/env python3
"""Offline PC-relative load/jsr evidence and Sec3→Sec2 candidate join."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'src'))
from pal_uni_parser import UNIFile
from uni_sec2_routes import selected_rows, candidate_rows

BASE = 0x8C010000
SIZE = 0x122820
TARGETS = (0x8C0BC848, 0x8C0BC890, 0x8C07D114, 0x8C081424)
KNOWN_VARIANT_BOUNDARY = {
    'getter': '0x8C0BC7F0',
    'd114_consumer': '0x8C0BC848',
    'call_site': '0x8C07D448',
    'selected_block_index': 1,
    'selected_block_offset': '0x68',
    'record_stride': 6,
    'tail_entry_index': 3,
    'tail_offset': '0xD8',
    'direct_bc890_literal_count': 0,
    'limit': 'Indirect callers and runtime reads remain unresolved.',
}


def word_literal_loads(code, base, value):
    """Linear candidates, including stack offsets and data decoded as code."""
    rows = []
    for off in range(0, len(code) - 1, 2):
        insn = struct.unpack_from('<H', code, off)[0]
        if insn >> 12 != 9:
            continue
        pos = off + 4 + (insn & 255) * 2
        if pos + 2 <= len(code) and struct.unpack_from('<H', code, pos)[0] == value:
            rows.append({'load': hex(base + off), 'pool': hex(base + pos),
                         'register': (insn >> 8) & 15})
    return rows




def adjacent_calls(code, base, targets):
    """Only adjacent mov.l @(disp,pc),Rn / jsr @Rn pairs; not a CFG proof."""
    result = []
    for off in range(0, len(code) - 3, 2):
        load, call = struct.unpack_from('<HH', code, off)
        reg = (load >> 8) & 15
        if load >> 12 != 13 or call != (0x400B | reg << 8):
            continue
        pool = ((base + off + 4) & ~3) + (load & 255) * 4
        pos = pool - base
        if not 0 <= pos <= len(code) - 4:
            continue
        target = struct.unpack_from('<I', code, pos)[0]
        if target in targets:
            result.append({'load': hex(base + off), 'call': hex(base + off + 2),
                           'pool': hex(pool), 'target': hex(target)})
    return result




def main():
    p = argparse.ArgumentParser()
    p.add_argument('image', type=Path)
    p.add_argument('corpus', type=Path)
    p.add_argument('--json', type=Path, required=True)
    args = p.parse_args()
    image = args.image.read_bytes()
    if len(image) < 256 + SIZE:
        p.error('truncated code image')
    code = image[256:256+SIZE]
    rows = []
    selected = []
    for path in sorted(args.corpus.rglob('*.UNI')):
        uni = UNIFile.parse(path.read_bytes())
        if 2 in uni.sections and 3 in uni.sections:
            for row in candidate_rows(uni.sections[2].data, uni.sections[3].data):
                rows.append({'file': path.name, **row})
            if 1 in uni.sections:
                for row in selected_rows(uni.sections[1].data, uni.sections[2].data, uni.sections[3].data):
                    selected.append({'file': path.name, **row})
    result = {'image_sha256': hashlib.sha256(image).hexdigest(),
              'related_offset_load_candidates': {
                  hex(offset): word_literal_loads(code, BASE, offset)
                  for offset in (0xEC, 0x224)},
              'offset_24c_load_candidates': word_literal_loads(code, BASE, 0x24C),
              'code_base': hex(BASE), 'code_size': SIZE,
              'calls': adjacent_calls(code, BASE, TARGETS),
              'literal_counts': {hex(t): code.count(struct.pack('<I', t)) for t in TARGETS},
              'known_variant_320_boundary': KNOWN_VARIANT_BOUNDARY,
              'candidate_rows': rows,
              'selected_rows': selected,
              'selected_summary': {status: sum(r['status'] == status for r in selected)
                                   for status in ('within_block1', 'outside_block1', 'missing_sec3_record')},
              'summary': {'files': len({r['file'] for r in rows}), 'records': len(rows),
                          'within_block1': sum(r['within_block1'] for r in rows)},
              'limit': 'Linear code candidates and structural joins do not establish runtime reachability.'}
    args.json.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps({k:v for k,v in result.items() if k not in ('candidate_rows', 'selected_rows')}, indent=2))


if __name__ == '__main__':
    main()
