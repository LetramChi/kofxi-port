#!/usr/bin/env python3
"""Compare completed Shen grab/supercancel damage traces across receptors."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct


def f32(value):
    return struct.unpack('<f', struct.pack('<f', value))[0]


def calculate(record, random_term):
    receiver = struct.unpack('<f', struct.pack('<I', record['receiver_scale_bits']))[0]
    bucket = struct.unpack('<f', struct.pack('<I', record['bucket_scale_bits']))[0]
    value = f32((record['parameter_byte'] + random_term) / 100.0)
    value = f32(f32(value * receiver) * bucket)
    result = int(f32(record['base'] * value))
    result = ((result + 32768) & 0xFFFF) - 32768
    return -1 if record['receiver'] & 0x00100000 else -max(1, result)


def load(artifact):
    meta = json.loads((artifact / 'scenario.json').read_text())
    if meta.get('status') != 'complete' or meta.get('returncode') != 0:
        raise ValueError(f'Run is not complete: {artifact}')
    if not meta.get('damage_trace'):
        raise ValueError(f'Damage tracing was not recorded: {artifact}')
    log = (artifact / 'stderr.txt').read_bytes()
    records = []
    components = None
    for line in log.decode().splitlines():
        if line.startswith('kofxi damage components: '):
            if components is not None:
                raise ValueError('Unpaired component trace')
            components = {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', line)}
            if components.keys() != {'base', 'parameter_byte', 'receiver_scale_bits', 'bucket_scale_bits'}:
                raise ValueError('Unexpected component fields')
            continue
        if not line.startswith('kofxi damage trace: '):
            continue
        record = {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', line)}
        required = {'selector', 'flags', 'record', 'receiver', 'parameter',
                    'parameter_flags', 'record_index', 'category', 'rng_before',
                    'rng_after', 'effect', 'cycles'}
        if record.keys() != required:
            raise ValueError(f'Unexpected trace fields: {line}')
        expected_rng = (record['rng_before'] * 0x41C64E6D + 0x3039) & 0xFFFFFFFF
        if record['rng_after'] != expected_rng:
            raise ValueError('Trace did not execute the expected single RNG step')
        record['random_value'] = (record['rng_after'] >> 16) & 0x7FFF
        record['random_term'] = (record['random_value'] * 9) // 32768 - 4
        if components is not None:
            record.update(components)
            components = None
            if calculate(record, record['random_term']) != record['effect']:
                raise ValueError('Captured components do not reproduce damage')
        records.append(record)
    if components is not None:
        raise ValueError('Missing damage trace after components')
    if len(records) != 3:
        raise ValueError(f'Expected three damage calls, got {len(records)}: {artifact}')
    return meta, records, hashlib.sha256(log).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('first', type=Path)
    parser.add_argument('second', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    first, a, ah = load(args.first)
    second, b, bh = load(args.second)
    if first['binary_sha256'] != second['binary_sha256']:
        raise ValueError('Receptor comparison requires the same binary')
    rows = []
    for i, (left, right) in enumerate(zip(a, b), 1):
        rows.append({'call': i, 'first': left, 'second': right,
                     'different_fields': [k for k in left if left[k] != right[k]]})
        if 'base' in left and 'base' in right:
            rows[-1]['random_term_swap'] = {
                'first_components_second_rng': calculate(left, right['random_term']),
                'second_components_first_rng': calculate(right, left['random_term'])}
            rows[-1]['same_random_term_comparison'] = [
                {'random_term': term,
                 'first_effect': calculate(left, term),
                 'second_effect': calculate(right, term)}
                for term in range(-4, 5)]
    result = {'status': 'observed', 'binary_sha256': first['binary_sha256'],
              'artifacts': [str(args.first), str(args.second)],
              'stderr_sha256': [ah, bh], 'calls': rows,
              'scope': 'Diagnostic C calculator arguments, RNG step and outputs. '
                       'Different RNG terms alone do not establish receptor scaling '
                       'equivalence; no native ABI or whole-game comparison claimed.'}
    args.out.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps([{'call': r['call'], 'different_fields': r['different_fields']}
                      for r in rows]))


if __name__ == '__main__':
    main()
