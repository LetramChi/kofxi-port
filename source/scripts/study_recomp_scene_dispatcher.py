#!/usr/bin/env python3
"""Extract the static continuation registration map from the generated dispatcher."""
import argparse
import hashlib
import json
import re
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, default=Path('build/recomp/games/kofxi/gen/kofxi_part_12.cpp'))
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    raw = args.source.read_bytes()
    body = raw.decode().split('// fn_8c0cd9c4: guest', 1)[1].split('// fn_8c0cdb98: guest', 1)[0]
    branches = [(0, '8c0cda4c'), (1, '8c0cda5e'), (2, '8c0cda70'),
                (3, '8c0cdab6'), (4, '8c0cdafc'), (5, '8c0cdb1a'),
                (6, '8c0cdb2c'), (7, '8c0cdb44'), ('default', '8c0cdb5c')]
    result = []
    for selector, label in branches:
        block = body.split(f'L_{label}:', 1)[1].split('return;', 1)[0]
        calls = re.findall(r'c.pc = (0x[0-9a-f]+)u; call_guest_direct\(c, m, (0x[0-9a-f]+)u,', block)
        if sum(target == '0x8c079b32' for _, target in calls) != 1:
            raise ValueError(f'Unexpected registration count in {label}')
        registration = block.split('call_guest_direct(c, m, 0x8c079b32u,', 1)[0]
        callback = re.findall(r'c.r\[4\] = (0x[0-9a-f]+)u;', registration)[-1]
        if 'c.r[5] = m.read32_fast(c.r[15] + 12u);' not in registration:
            raise ValueError('Unresolved task argument')
        result.append({'selector': selector, 'entry_pc': f'0x{label}',
                       'callback': callback, 'calls_in_order': calls,
                       'registration_second_argument': 'original r4',
                       'writes_mode_13_after_registration': selector == 6})
    args.out.write_text(json.dumps({
        'dispatcher': '0x8C0CD9C4', 'source': str(args.source),
        'source_sha256': hashlib.sha256(raw).hexdigest(),
        'common_calls': ['0x8C095814', '0x8C0A39C8'],
        'scene_0102': {'calls': ['0x8C079B50(original r4)', '0x8C095568'], 'skips_selector': True},
        'branches': result,
        'limits': ['Static extraction; no runtime invocation or callback execution proof',
                   'Selector 3 and 5 exist in dispatcher but are absent from recovered selector return set',
                   'No winner, round-end, or Arcade advancement label is inferred from callback addresses']
    }, indent=2) + '\n')
    print(f'Extracted {len(result)} continuation registrations')


if __name__ == '__main__':
    main()
