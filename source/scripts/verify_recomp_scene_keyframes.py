#!/usr/bin/env python3
"""Compare recovered scene C with native functions on original Arcade RAM states."""
import argparse
import hashlib
import json
import re
import subprocess
from collections import Counter
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=Path('build/recomp/kofxi_verify_uni_scene_transition'))
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    index_path = Path('docs/research/runtime/f4-scene-selector-keyframes-2026-10-10.json')
    index = json.loads(index_path.read_text())
    entries = [entry for capture in index['captures'] for entry in capture['keyframes']]
    payload_path = Path('decrypted/ax3201p01.fmem1.dec')
    payload = payload_path.read_bytes()
    targets = {'8c0cd9c4', '8c0cd84c', '8c095814', '8c095568', '8c095600',
               '8c095668', '8c095718', '8c095732', '8c079b32', '8c079b50',
               '8c0cec3c', '8c0cec4a', '8c0cee14', '8c0ceec4', '8c0eb008',
               '8c0eb054', '8c0cecec', '8c0ced80', '8c0a39c8', '8c0a3af0', '8c0a3b50'}
    ranges = {}
    for source in Path('build/recomp/games/kofxi/gen').glob('kofxi_part_*.cpp'):
        for name, start, end in re.findall(r'// fn_([0-9a-f]+): guest (0x[0-9a-f]+)\.\.(0x[0-9a-f]+)', source.read_text()):
            if name in targets:
                ranges[name] = (int(start, 16), int(end, 16))
    if set(ranges) != targets:
        raise ValueError('Missing native function ranges')
    for entry in entries:
        raw = Path(entry['path']).read_bytes()
        if hashlib.sha256(raw).hexdigest() != entry['sha256']:
            raise ValueError(f"Snapshot changed: {entry['path']}")
        for name, (start, end) in ranges.items():
            if raw[start-0x8C000000:end-0x8C000000] != payload[start-0x8C00FF00:end-0x8C00FF00]:
                raise ValueError(f"Native code differs in {name}: {entry['path']}")
    run = subprocess.run([str(args.binary), str(payload_path), *[entry['path'] for entry in entries]],
                         text=True, capture_output=True)
    if run.returncode:
        raise RuntimeError(run.stdout + run.stderr)
    if f'PASS: {len(entries)*2} captured-state' not in run.stdout:
        raise ValueError('Missing completion result')
    selectors = Counter(re.findall(r' selector result=(\d+)', run.stdout))
    callbacks = Counter(re.findall(r' dispatcher result=0 callback=([0-9a-f]+)', run.stdout))
    args.out.write_text(json.dumps({
        'status': 'passed', 'snapshots': entries, 'cases': len(entries)*2,
        'native_code_ranges_unchanged': ranges, 'selector_counts': selectors,
        'callback_counts': callbacks, 'stdout': run.stdout,
        'sha256': {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in
                   [args.binary, payload_path, index_path, Path('decomp/kofxi/src/uni.c'),
                    Path('recomp/tools/verify_uni_scene_transition.cpp')]},
        'limits': ['Isolated calls on captured RAM with a synthetic task at 0x8CFF0000',
                   'Full RAM comparison excludes private fixture stack 0x8C00D000..0x8C00E000',
                   'No temporal invocation, callback execution, CPU ABI, cycles or IRQ proof']
    }, indent=2) + '\n')
    print(f'PASS: {len(entries)*2} cases; selector counts {dict(selectors)}; callbacks {dict(callbacks)}')


if __name__ == '__main__':
    main()
