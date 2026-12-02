#!/usr/bin/env python3
"""Repeat isolated Quick Shift sessions and report deadlines around the shift.

Every repetition gets a new output directory. No live pad input, and the
scenario is non-interactive, so the guest plays the same scripted inputs.
"""
import argparse
import csv
import json
import math
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def prepare(args, out):
    env = {k: v for k, v in os.environ.items() if not k.startswith(('KOFXI_', 'DREAM_'))}
    subprocess.run([sys.executable, str(ROOT / 'scripts/run_recomp_versus.py'),
                    '--scenario', str(args.scenario.resolve()), '--headless', '--dry-run',
                    '--binary', str(args.binary.resolve()), '--out', str(out)],
                   cwd=ROOT, env=env, check=True, stdout=subprocess.DEVNULL)
    return json.loads((out / 'scenario.json').read_text())['command']


def run(args, out, index):
    command = prepare(args, out)
    command += ['--window', '--settings', str(out / 'settings.txt')]
    if args.unthrottled:
        command.append('--unthrottled')
    command += ['--present-mode', args.present]
    if args.audio:
        command.remove('--no-audio')
    env = {k: v for k, v in os.environ.items() if not k.startswith(('KOFXI_', 'DREAM_'))}
    env.update(KOFXI_VERSUS_SPEC=str(out / 'scenario.native'), KOFXI_VERSUS_OUT=str(out),
               KOFXI_SAVE_DIR=str(out / 'save'),
               KOFXI_HOST_FRAME_TIMES=str(out / 'frames.csv'),
               KOFXI_SLOW_FRAME_MS=str(args.slow_ms))
    with (out / 'run.log').open('w') as log:
        proc = subprocess.run(command, cwd=ROOT, env=env, stdout=log,
                              stderr=subprocess.STDOUT, timeout=900)
    events = [json.loads(line) for line in (out / 'events.ndjson').read_text().splitlines()]
    if proc.returncode or any(e['kind'] == 'error' for e in events):
        raise ValueError(f'run failed: {out}')
    origin = next(e['frame'] for e in events if e['kind'] == 'ready')
    with (out / 'frames.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    intervals = []
    previous = None
    for row in rows:
        frame, ns = int(row['frame']), int(row['host_nanoseconds'])
        if previous is not None and frame > origin:
            intervals.append((frame - origin, (ns - previous) / 1e6))
        previous = ns
    ordered = sorted(value for _, value in intervals)
    shift = first_shift(events)
    slow = [(f, ms) for f, ms in intervals if ms > args.report_ms]
    near = [(f, round(ms, 3)) for f, ms in slow if shift is not None and shift - 30 <= f <= shift + 120]
    audio = next((line for line in (out / 'run.log').read_text().splitlines()
                  if line.startswith('audio: ') and 'samples played' in line), '')
    return dict(repetition=index, directory=str(out.relative_to(ROOT)), ready=origin,
                shift_frame=shift,
                p50_ms=percentile(ordered, .50), p99_ms=percentile(ordered, .99),
                max_ms=max(ordered), over_report=len(slow), over_20ms=sum(ms > 20 for _, ms in intervals),
                slow_near_shift=near, audio=audio.strip(),
                digest_sha256=digest(out))


def digest(out):
    import hashlib
    path = out / 'render-digest.csv'
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.exists() else None


def percentile(ordered, fraction):
    if not ordered:
        raise ValueError('no combat intervals')
    return ordered[math.ceil(len(ordered) * fraction) - 1]


def first_shift(events):
    """First fight frame where the active character changes on either side."""
    last = {1: None, 2: None}
    for event in events:
        if event['kind'] != 'sample':
            continue
        for player in event['players']:
            side = player['player']
            char = player['char_id']
            if last[side] is not None and char != last[side]:
                return event['fight_frame']
            last[side] = char
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'build/recomp-vk/games/kofxi/kofxi_boot')
    parser.add_argument('--scenario', type=Path,
                        default=ROOT / 'recomp/scenarios/f4-teams-quick-shift-shen-window.toml')
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--repeat', type=int, default=3)
    parser.add_argument('--present', default='immediate')
    parser.add_argument('--audio', action='store_true')
    parser.add_argument('--unthrottled', action='store_true')
    parser.add_argument('--slow-ms', type=int, default=20)
    parser.add_argument('--report-ms', type=float, default=20.0)
    args = parser.parse_args()
    output = args.out.resolve()
    output.mkdir(parents=True, exist_ok=False)
    results = []
    for index in range(args.repeat):
        out = output / f'run-{index}'
        results.append(run(args, out, index))
        print(json.dumps(results[-1]), flush=True)
    summary = dict(scenario=str(args.scenario), present=args.present, audio=args.audio,
                   unthrottled=args.unthrottled, repetitions=results)
    summary['all_over_20ms'] = sum(r['over_20ms'] for r in results)
    summary['stable_shift'] = len({r['shift_frame'] for r in results}) == 1
    collected = [r['digest_sha256'] for r in results]
    summary['digest_collected'] = all(collected)
    summary['digest_stable'] = bool(all(collected)) and len(set(collected)) == 1
    (output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n')
    print(json.dumps({k: v for k, v in summary.items() if k != 'repetitions'}, indent=2))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
