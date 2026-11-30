#!/usr/bin/env python3
"""Verify directed resource dispatch on the known four-actor frame3650 snapshot.

The dispatcher is semantic C. Its 003A handler remains guest; --handler-only
tests the unaccepted semantic prototype and currently fails composition.
This does not accept natural runtime entries or remove an A029 dependency.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
ACTORS = {0x8c197594, 0x8c198398, 0x8c19919c, 0x8c19bbec}
SELECTORS = list(range(0x100, 0x108)) + [0x3a, 0x3b, 0x4a]
RESULT = re.compile(r'^A029_RESOURCE_CAPTURE_PASS actor=([0-9a-f]{8}) selector=([0-9a-f]+) result=([0-9a-f]{8}) directed_call=1$', re.M)
CONTRACT = re.compile(r'^A029_RESOURCE_C_CONTRACT root=([0-9a-f]{8}) handler_direct_original_bridges=(\d+)$', re.M)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def evaluate(selector, process, root=0x8c0c6338):
    rows = RESULT.findall(process.stdout)
    contracts = CONTRACT.findall(process.stdout)
    expected_bridges = 1 if root == 0x8c0c6338 and selector in (0x3a, 0x3b, 0x4a) else 0
    ok = (process.returncode == 0 and len(rows) == len(ACTORS)
          and {int(a, 16) for a, s, r in rows} == ACTORS
          and all(int(s, 16) == selector for a, s, r in rows)
          and len(contracts) == len(ACTORS)
          and all(int(a, 16) == root and int(n) == expected_bridges for a, n in contracts))
    return dict(selector=hex(selector), passed=ok, returncode=process.returncode,
                expected_direct_handler_bridges=expected_bridges,
                results=[dict(actor=hex(int(a, 16)), result=hex(int(r, 16))) for a, s, r in rows],
                stdout=process.stdout, stderr=process.stderr)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--verifier', type=Path, required=True)
    parser.add_argument('--rom', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--handler-only', action='store_true', help='compare 0C3B34 directly instead of its dispatcher')
    args = parser.parse_args()
    session_path = args.capture / 'session.json'
    session = json.loads(session_path.read_text(encoding='utf-8'))
    if session.get('status') != 'complete' or session.get('max_frames') != 3651:
        raise ValueError('requires the complete 3651-frame corpus')
    ram_path = args.capture / 'keyframe-0000003650.ram'
    ram = ram_path.read_bytes()
    if len(ram) != 0x1000000:
        raise ValueError('requires exact 16 MiB RAM')
    rom = args.rom.read_bytes()
    if len(rom) != 0x800000 or digest(args.rom) != session.get('rom_sha256', {}).get('ax3201p01.fmem1.dec'):
        raise ValueError('ROM identity differs from capture')
    events_path = args.capture / 'events.ndjson'
    with events_path.open(encoding='utf-8') as stream:
        frames = [r for line in stream
                  if (r := json.loads(line)).get('kind') == 'frame' and r.get('frame') == 3650]
    if len(frames) != 1 or {a['object'] for a in frames[0]['actors']} != ACTORS:
        raise ValueError('capture actors differ from the directed C++ mode')
    manifest_path = ROOT / 'docs/decomp/kofxi/function_manifest.json'
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))['functions']
    code_identity = []
    for address in (0x8c0c6338, 0x8c0c6200):
        size = manifest[hex(address)]['body_size_bytes']
        if not isinstance(size, int) or size <= 0:
            raise ValueError('missing measured body size')
        actual = ram[address & 0xffffff:(address & 0xffffff) + size]
        expected = rom[address - 0x8c00ff00:address - 0x8c00ff00 + size]
        if len(expected) != size or actual != expected:
            raise ValueError('captured dispatcher/leaf code differs from ROM')
        code_identity.append(dict(address=hex(address), bytes=size, sha256=hashlib.sha256(actual).hexdigest()))
    env = {k: v for k, v in os.environ.items() if not k.startswith(('KOFXI_', 'DREAM_'))}
    env['KOFXI_VERIFY_RESOURCE_CAPTURE_RAM'] = str(ram_path.resolve())
    if args.handler_only:
        env['KOFXI_VERIFY_RESOURCE_HANDLER_ONLY'] = '1'
    selectors = [0x3a, 0x3b, 0x4a] if args.handler_only else SELECTORS
    root = 0x8c0c3b34 if args.handler_only else 0x8c0c6338
    runs = []
    for selector in selectors:
        env['KOFXI_VERIFY_RESOURCE_CAPTURE_SELECTOR'] = hex(selector)
        process = subprocess.run([str(args.verifier.resolve()), str(args.rom.resolve())], env=env,
                                 text=True, encoding='utf-8', errors='replace', capture_output=True, timeout=180)
        runs.append(evaluate(selector, process, root))
        print(f'selector={selector:#06x} passed={runs[-1]["passed"]}', flush=True)
    nonzero = sum(int(row['result'], 16) != 0 for run in runs for row in run['results'])
    report = dict(scope=__doc__, passed=all(r['passed'] for r in runs) and nonzero > 0,
                  root=hex(root), frame=3650, stack_arguments_after_context=[0, 0], expected_calls=len(selectors) * len(ACTORS),
                  calls=sum(len(r['results']) for r in runs), nonzero_results=nonzero,
                  ram_sha256=digest(ram_path), rom_sha256=digest(args.rom),
                  session_sha256=digest(session_path), events_sha256=digest(events_path),
                  verifier_sha256=digest(args.verifier), script_sha256=digest(Path(__file__)),
                  manifest_sha256=digest(manifest_path), code_identity=code_identity, runs=runs)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes((json.dumps(report, indent=2) + '\n').encode('utf-8'))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        print(f'FAIL: {error}', file=sys.stderr)
        sys.exit(1)
