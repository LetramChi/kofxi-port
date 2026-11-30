#!/usr/bin/env python3
"""Paired renderer comparison with fresh saves, no live pad input and per-render parity."""
import argparse
import csv
from datetime import datetime, timezone
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def frame_stats(rows, origin):
    intervals = []
    previous = None
    for row in rows:
        frame, ns = int(row['frame']), int(row['host_nanoseconds'])
        if previous is not None and frame > origin:
            intervals.append((ns - previous) / 1e6)
        previous = ns
    if not intervals:
        raise ValueError('No hay intervalos de combate')
    ordered = sorted(intervals)
    return dict(frames=len(ordered), p50_ms=ordered[math.ceil(len(ordered) * .5) - 1],
                p99_ms=ordered[math.ceil(len(ordered) * .99) - 1], max_ms=max(ordered),
                over_20ms=sum(ms > 20 for ms in ordered))


def run(args, output, reference):
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('KOFXI_', 'DREAM_')) or key == 'KOFXI_DECRYPTED_DIR'}
    subprocess.run([sys.executable, str(ROOT / 'scripts/run_recomp_versus.py'),
                    '--scenario', str(args.scenario.resolve()), '--headless', '--dry-run',
                    '--binary', str(args.binary.resolve()), '--out', str(output)],
                   cwd=ROOT, env=env, check=True)
    metadata = json.loads((output / 'scenario.json').read_text())
    command = metadata['command'] + ['--window', '--present-mode', 'immediate',
                                     '--settings', str(output / 'settings.txt')]
    if not args.paced:
        command.append('--unthrottled')
    if args.audio:
        command.remove('--no-audio')
    env.update(KOFXI_VERSUS_SPEC=str(output / 'scenario.native'),
               KOFXI_VERSUS_OUT=str(output), KOFXI_SAVE_DIR=str(output / 'save'),
               KOFXI_HOST_FRAME_TIMES=str(output / 'frames.csv'), KOFXI_SLOW_FRAME_MS='20',
               DREAM_RENDER_DIGEST=str(output / 'render-digest.csv'))
    if reference:
        env['KOFXI_TEXTURE_REFERENCE'] = '1'
    if args.texture_trace:
        env['KOFXI_TEXTURE_TRACE'] = str(output / 'textures.csv')
    (output / 'measurement.json').write_text(json.dumps(dict(command=command, env={
        key: val for key, val in env.items() if key.startswith(('KOFXI_', 'DREAM_'))}), indent=2))
    with (output / 'run.log').open('w') as log:
        subprocess.run(command, cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT,
                       check=True, timeout=300)
    events = [json.loads(line) for line in (output / 'events.ndjson').read_text().splitlines()]
    if any(e['kind'] == 'error' for e in events) or not any(e['kind'] == 'complete' for e in events):
        raise ValueError(f'Escenario incompleto: {output}')
    origin = next(e['frame'] for e in events if e['kind'] == 'ready')
    with (output / 'frames.csv').open() as stream:
        stats = frame_stats(csv.DictReader(stream), origin)
    stats['origin'] = origin
    stats['render_digest_sha256'] = hashlib.sha256((output / 'render-digest.csv').read_bytes()).hexdigest()
    stats['sample_sha256'] = hashlib.sha256('\n'.join(json.dumps(e, sort_keys=True) for e in events
        if e['kind'] == 'sample').encode()).hexdigest()
    return stats


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'build/recomp-vk/games/kofxi/kofxi_boot')
    parser.add_argument('--scenario', type=Path, default=ROOT / 'recomp/scenarios/f4-teams-quick-shift-window.toml')
    parser.add_argument('--out', type=Path)
    parser.add_argument('--texture-trace', action='store_true', help='CSV voluminoso; añade I/O al coste medido')
    parser.add_argument('--paced', action='store_true', help='Ritmo real del guest; no busca el techo del renderer')
    parser.add_argument('--audio', action='store_true', help='Abrir el dispositivo de audio del host')
    args = parser.parse_args()
    output = (args.out or ROOT / 'artifacts/modes-perf' / datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S.%fZ')).resolve()
    output.mkdir(parents=True, exist_ok=False)
    result = dict(binary_sha256=hashlib.sha256(args.binary.read_bytes()).hexdigest(),
                  scenario_sha256=hashlib.sha256(args.scenario.read_bytes()).hexdigest(),
                  paced=args.paced, audio=args.audio, texture_trace=args.texture_trace)
    for name in ('reference', 'lookup'):
        result[name] = run(args, output / name, name == 'reference')
        (output / 'comparison.json').write_text(json.dumps(result, indent=2) + '\n')
    result['render_parity'] = result['reference']['render_digest_sha256'] == result['lookup']['render_digest_sha256']
    result['sample_parity'] = result['reference']['sample_sha256'] == result['lookup']['sample_sha256']
    result['target_met'] = result['lookup']['max_ms'] <= 20 and result['lookup']['p99_ms'] <= 17.5
    (output / 'comparison.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))
    return 0 if result['render_parity'] and result['sample_parity'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
