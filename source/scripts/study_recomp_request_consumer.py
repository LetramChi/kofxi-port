#!/usr/bin/env python3
"""Preserve static evidence of request queue consumption and packet submission."""
import argparse
import hashlib
import json
import re
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--gen', type=Path, default=Path('build/recomp/games/kofxi/gen'))
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    addresses = ('031e54', '031eb0', '04b3d4', '055784', '05567c', '0556f0')
    found = {}
    for path in sorted(args.gen.glob('kofxi_part_*.cpp')):
        raw = path.read_bytes()
        for address in addresses:
            match = re.search(r'// fn_8c' + address + r': guest (0x[0-9a-f]+)\.\.(0x[0-9a-f]+)\n(.*?)(?=\n// \w+: guest|\Z)', raw.decode(), re.S)
            if not match:
                continue
            body = match[3]
            found[address] = {
                'source': str(path), 'source_sha256': hashlib.sha256(raw).hexdigest(),
                'start': match[1], 'end': match[2],
                'instructions': re.findall(r'// (0x[0-9a-f]+: [^\n]+)', body),
                'direct_calls': re.findall(r'c.pc = (0x[0-9a-f]+)u; call_guest_direct\(c, m, (0x[0-9a-f]+)u', body),
                'resolved_literals': re.findall(r'c.r\[(\d+)\] = (0x[0-9a-f]+)u;', body),
            }
    missing = set(addresses) - found.keys()
    if missing:
        raise ValueError(f'Missing generated functions: {sorted(missing)}')
    args.out.write_text(json.dumps({
        'evidence_kind': 'static generated SH-4 instruction and literal inventory',
        'functions': found,
        'limits': ['No runtime execution proof', 'No recovered C activation',
                   'Opcode 18 is serialized into a packet; no SH-4 opcode handler established'],
    }, indent=2) + '\n')
    print(f'Extracted {len(found)} functions')


if __name__ == '__main__':
    main()
