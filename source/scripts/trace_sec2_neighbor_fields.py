#!/usr/bin/env python3
"""Trace Sec1-derived neighbors of the Sec2 action gate; offline evidence."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'src'))
from pal_uni_parser import UNIFile
from uni_sec2_routes import selected_rows
from trace_sec2_indirect import BASE, SIZE, word_literal_loads


def neighbor_values(record):
    if len(record) != 22:
        raise ValueError('Expected one complete 22-byte Sec1 record')
    words = struct.unpack('<11H', record)
    return {'word2': words[2], 'word5': words[5],
            'output8_mask': words[5] & 0x3F00,
            'output10_selector': words[2] >> 8}


def direct_pattern(selector, table):
    """8111C direct branch; selectors >=35 require another resource."""
    if not 0 <= selector < 35 or len(table) != 32:
        raise ValueError('Expected direct selector 0..34 and 32-word table')
    if selector in (0, 1):
        return 0
    if selector == 18:
        return 1
    return table[selector - (2 if selector <= 17 else 3)]


WINDOWS = {
    'sec1_selector_decode': (0x8C07D18C, 0x8C07D1D2),
    'sec1_mask_decode': (0x8C07D2A0, 0x8C07D2EE),
    'object_reader': (0x8C0E483C, 0x8C0E48D0),
    'mask_selector_dispatch': (0x8C08104C, 0x8C08111C),
    'direct_lookup': (0x8C08111C, 0x8C0811F8),
    'state_writer': (0x8C07BC1C, 0x8C07BE0C),
}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('image', type=Path)
    p.add_argument('corpus', type=Path)
    p.add_argument('--json', required=True, type=Path)
    args = p.parse_args()
    image = args.image.read_bytes()
    if len(image) < 256 + SIZE:
        p.error('truncated code image')
    code = image[256:256+SIZE]
    table = struct.unpack_from('<32H', code, 0x8C110F80 - BASE)
    rows, files = [], []
    for path in sorted(args.corpus.rglob('*.UNI')):
        raw = path.read_bytes()
        uni = UNIFile.parse(raw)
        if not {1, 2, 3} <= uni.sections.keys() or len(uni.sections[2].data) != 256:
            continue
        routes = selected_rows(*(uni.sections[i].data for i in (1, 2, 3)))
        data = uni.sections[1].data
        start = struct.unpack_from('<H', data, 8)[0]
        name = str(path.relative_to(args.corpus))
        files.append({'file': name, 'sha256': hashlib.sha256(raw).hexdigest()})
        for route in routes:
            pos = start + 2 + 22 * route['sec1_record']
            values = neighbor_values(data[pos:pos+22])
            selector = values['output10_selector']
            pattern = direct_pattern(selector, table) if selector < 35 else None
            rows.append({'file': name, 'sec1_offset': pos, **route, **values,
                         'direct_pattern': pattern,
                         'combined_mask_candidate': (values['output8_mask'] | pattern)
                         if pattern is not None else None})
    result = {'image_sha256': hashlib.sha256(image).hexdigest(), 'files': files,
              'rows': rows, 'direct_lookup_words': table,
              'load_candidates': {hex(v): word_literal_loads(code, BASE, v) for v in (0x248, 0x24A)},
              'windows': {k: {'start': hex(a), 'end_exclusive': hex(b),
                               'hex': code[a-BASE:b-BASE].hex()} for k, (a, b) in WINDOWS.items()},
              'summary': {'routes': len(rows), 'files': len(files),
                          'masks': dict(Counter(r['output8_mask'] for r in rows)),
                          'selectors': dict(Counter(r['output10_selector'] for r in rows)),
                          'indirect_selectors': sum(r['direct_pattern'] is None for r in rows)},
              'limit': 'Values for structurally selected Sec1 types 1/3; no runtime gate or byte selector reachability demonstrated. Neighbor fields originate in Sec1, not Sec2.'}
    args.json.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result['summary'], indent=2))


if __name__ == '__main__':
    main()
