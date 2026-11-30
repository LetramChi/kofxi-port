#!/usr/bin/env python3
"""Compare selected Sec2 words with the first Sec5 dispatch table, offline."""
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


def dispatch_lookup(data, action):
    """Bound lookup to first directory block; preserve type-zero entries."""
    if len(data) < 2:
        return {'status': 'invalid_sec5'}
    start = struct.unpack_from('<H', data)[0]
    if start < 2 or start % 2 or start + 6 > len(data):
        return {'status': 'invalid_sec5'}
    offsets = struct.unpack_from(f'<{start // 2}H', data)
    if any(x != 65535 and not start <= x <= len(data) for x in offsets):
        return {'status': 'invalid_sec5'}
    end = min([x for x in offsets if start < x <= len(data)] + [len(data)])
    if start + 6 > end:
        return {'status': 'invalid_sec5'}
    count = (end - start - 6) // 4
    meta = {'block_start': start, 'block_end': end, 'physical_records': count,
            'header_words': list(struct.unpack_from('<3H', data, start))}
    if action < 0 or action >= count:
        return {'status': 'outside_dispatch', **meta}
    pos = start + 6 + action * 4
    entry, kind, slot = struct.unpack_from('<HBB', data, pos)
    return {'status': 'within_dispatch', **meta, 'offset': pos,
            'sec4_entry': entry, 'type': kind, 'slot': slot}


def analyze(corpus):
    files, rows = [], []
    for path in sorted(corpus.rglob('*.UNI')):
        raw = path.read_bytes()
        uni = UNIFile.parse(raw)
        name = str(path.relative_to(corpus))
        record = {'file': name, 'sha256': hashlib.sha256(raw).hexdigest()}
        if not {1, 2, 3, 5} <= uni.sections.keys():
            files.append({**record, 'status': 'missing_sections'})
            continue
        if len(uni.sections[2].data) != 256:
            files.append({**record, 'status': 'unsupported_sec2_size'})
            continue
        routes = selected_rows(*(uni.sections[i].data for i in (1, 2, 3)))
        files.append({**record, 'status': 'analyzed', 'routes': len(routes)})
        for route in routes:
            ref = route['reference']
            value = ref['sec2_word1_s16'] if ref else None
            lookup = dispatch_lookup(uni.sections[5].data, value) if value is not None else {'status': 'unresolved_route'}
            rows.append({'file': name, **route, 'value_s16': value, 'dispatch': lookup})
    return {'files': files, 'rows': rows,
            'summary': {'routes': len(rows),
                        'unique_sec2_words': len({(r['file'], r['reference']['sec2_index']) for r in rows if r['value_s16'] is not None}),
                        'values': dict(sorted(Counter(r['value_s16'] for r in rows if r['value_s16'] is not None).items())),
                        'dispatch_status': dict(Counter(r['dispatch']['status'] for r in rows)),
                        'dispatch_types': dict(Counter(r['dispatch'].get('type') for r in rows if r['dispatch']['status'] == 'within_dispatch'))},
            'limit': 'Numeric compatibility only. First Sec5 block, physical bounds; no runtime reachability or gameplay semantics established.'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('corpus', type=Path)
    parser.add_argument('--json', required=True, type=Path)
    args = parser.parse_args()
    result = analyze(args.corpus)
    args.json.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result['summary'], indent=2))


if __name__ == '__main__':
    main()
