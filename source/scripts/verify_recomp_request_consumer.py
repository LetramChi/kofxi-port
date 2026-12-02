#!/usr/bin/env python3
"""Verify request consumer C on captured RAM and directed queue fixtures."""
import argparse
import hashlib
import itertools
import json
import re
import subprocess
import struct
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=Path('build/recomp/kofxi_verify_uni_scene_transition'))
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--abi', action='store_true',
                        help='gates the CPU adapter (--request-consumer-abi) instead of the C body: '
                             'the same snapshots and directed fixtures, compared on r0, ordered '
                             'accesses, full RAM and the full Ctx')
    args = parser.parse_args()
    index_path = Path('docs/research/runtime/f4-scene-selector-keyframes-2026-10-10.json')
    index = json.loads(index_path.read_text())
    entries = [entry for capture in index['captures'] for entry in capture['keyframes']]
    payload_path = Path('decrypted/ax3201p01.fmem1.dec')
    payload = payload_path.read_bytes()
    targets = {'8c04b3d4', '8c055784', '8c04be14', '8c05567c', '8c0556f0', '8c0336a8'}
    ranges = {}
    for source in Path('build/recomp/games/kofxi/gen').glob('kofxi_part_*.cpp'):
        for name, start, end in re.findall(r'// fn_([0-9a-f]+): guest (0x[0-9a-f]+)\.\.(0x[0-9a-f]+)', source.read_text()):
            if name in targets:
                ranges[name] = (int(start, 16), int(end, 16))
    if set(ranges) != targets:
        raise ValueError('Missing native ranges')
    rows = []
    for entry in entries:
        raw = Path(entry['path']).read_bytes()
        if hashlib.sha256(raw).hexdigest() != entry['sha256']:
            raise ValueError(f"Changed snapshot: {entry['path']}")
        for name, (start, end) in ranges.items():
            if raw[start-0x8C000000:end-0x8C000000] != payload[start-0x8C00FF00:end-0x8C00FF00]:
                raise ValueError(f"Changed root/dependency code: {name}")
        mode = '--request-consumer-abi' if args.abi else '--request-consumer'
        marker = 'PASS consumer ABI' if args.abi else 'PASS consumer'
        run = subprocess.run([str(args.binary), str(payload_path), mode, entry['path']],
                             capture_output=True, text=True, timeout=120)
        if run.returncode or marker not in run.stdout:
            raise RuntimeError(run.stdout + run.stderr)
        rows.append({'snapshot': entry, 'stdout': run.stdout})
    fixture_path = 'artifacts/arcade-runs/20261010T140935.195789Z/keyframe-0000007200.ram'
    directed = []
    for mask, cursor, output, pending in itertools.product([0, 1, 85, 255], [0, 7], [0, 31, 32], [0, 1, 4, 8]):
        fixture = mask | (cursor << 8) | (output << 16) | (pending << 24)
        mode = '--request-consumer-abi' if args.abi else '--request-consumer-directed'
        marker = 'PASS consumer ABI' if args.abi else 'PASS consumer'
        run = subprocess.run([str(args.binary), str(payload_path), mode, fixture_path, str(fixture)],
                             capture_output=True, text=True, timeout=120)
        if run.returncode or 'PASS consumer' not in run.stdout:
            raise RuntimeError(f'Fixture {fixture}: {run.stdout}{run.stderr}')
        directed.append({'mask': mask, 'cursor': cursor, 'output_count': output, 'pending': pending,
                         'fixture': fixture, 'stdout': run.stdout})
    hashes = [args.binary, payload_path, index_path, Path('decomp/kofxi/src/uni.c'),
              Path('decomp/kofxi/include/uni.h'), Path('recomp/tools/verify_uni_scene_transition.cpp'), Path(__file__)]
    completions = []
    excluded_completions = []
    for entry in entries:
        system = struct.unpack_from('<I', Path(entry['path']).read_bytes(), 0x13E044)[0]
        if system == 0:
            excluded_completions.append({'path': entry['path'], 'reason': 'Completion requires initialized RAM system'})
            continue
        run = subprocess.run([str(args.binary), str(payload_path), '--request-completion', entry['path']],
                             capture_output=True, text=True, timeout=120)
        if run.returncode or 'PASS completion' not in run.stdout:
            raise RuntimeError(run.stdout + run.stderr)
        completions.append({'path': entry['path'], 'stdout': run.stdout})
    for count in [0, 1, 2, 31, 32, 33, 0xFFFFFFFF, 0x80000000]:
        run = subprocess.run([str(args.binary), str(payload_path), '--request-completion', fixture_path, str(count)],
                             capture_output=True, text=True, timeout=120)
        if run.returncode or 'PASS completion' not in run.stdout:
            raise RuntimeError(run.stdout + run.stderr)
        completions.append({'path': fixture_path, 'directed_output_count': count, 'stdout': run.stdout})
    args.out.write_text(json.dumps({
        'status': 'passed', 'captured_cases': rows, 'directed_snapshot': fixture_path,
        'directed_cases': directed, 'code_ranges_checked': ranges,
        'completion_cases': completions, 'excluded_completion_cases': excluded_completions,
        'hashes': {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in hashes},
        'limits': ['Isolated calls; no temporal execution proof or boot activation',
                   'RAM accesses >=8C130000; final full RAM except private stack D000..E000',
                   'Original status reader, transfer primitives, notification and error dependencies remain',
                   'Six listed code ranges checked, not the full transitive dependency graph',
                   'Directed capacity 8; no 32-success batch coverage',
                   'CPU/SR/IRQ/cycles and receiver execution excluded'],
    }, indent=2) + '\n')
    if args.abi:
        print(f'PASS: {len(rows)} captured + {len(directed)} directed consumer ABI cases; adapter vs '
              f'original on r0, ordered accesses, full RAM and full Ctx (next_event normalised to the '
              f'bare harness invariant); delivered IRQ/RTE excluded')
    else:
        print(f'PASS: {len(rows)} captured + {len(directed)} directed consumer/sender cases; {len(completions)} completion cases; {len(excluded_completions)} completion states excluded by precondition')


if __name__ == '__main__':
    main()
