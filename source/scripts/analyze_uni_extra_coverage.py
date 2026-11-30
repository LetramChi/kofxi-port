#!/usr/bin/env python3
"""Count observed UNI extra-handler calls and check the instrumented replay."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compare_arcade_frames import frames
from describe_extra_nibbles import HANDLERS


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('session', type=Path)
    parser.add_argument('--reference', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    meta = json.loads((args.session / 'session.json').read_text(encoding='utf-8'))
    reference_meta = json.loads((args.reference / 'session.json').read_text(encoding='utf-8'))
    if meta['status'] != 'complete' or reference_meta['status'] != 'complete':
        raise ValueError('Both replay sessions must be complete')
    if meta['binary_sha256'] != reference_meta['binary_sha256']:
        raise ValueError('Instrumentation control must use the same executable')
    probe = args.session / 'uni-probe/events.ndjson'
    if not meta.get('uni_probe', {}).get('calls_only'):
        raise ValueError('Use --uni-calls-only: older full-probe headers do not establish indirect-call coverage')
    targets = {int(address, 16): nibble for nibble, address in HANDLERS.items()}
    requested = meta.get('instrumentation_environment', {}).get('KOFXI_UNI_TRACE_CALLS', '')
    if {int(value, 16) for value in requested.split(',') if value} != set(targets):
        raise ValueError('Session metadata must show all seven requested handler targets')
    counts = {nibble: Counter() for nibble in HANDLERS}
    callers = {nibble: Counter() for nibble in HANDLERS}
    spans = {}
    previous_cycle = -1
    with probe.open(encoding='utf-8') as stream:
        header = json.loads(next(stream))
        if header.get('scope') != 'all-session-direct-and-indirect-calls':
            raise ValueError('Trace header does not establish direct and indirect call coverage')
        for line in stream:
            row = json.loads(line)
            if row.get('kind') != 'guest_call' or row['target'] not in targets:
                continue
            if row['cycles'] < previous_cycle:
                raise ValueError('Call trace cycles are not monotonic')
            previous_cycle = row['cycles']
            nibble = targets[row['target']]
            counts[nibble][str(row['r6'] & 255)] += 1
            callers[nibble][hex(row['caller'])] += 1
            spans.setdefault(nibble, [row['frame'], row['frame']])[1] = row['frame']
    actual = list(frames(args.session / 'events.ndjson'))
    expected = list(frames(args.reference / 'events.ndjson'))
    complete = len(actual) == len(expected) == meta['max_frames'] == reference_meta['max_frames']
    differences = []
    if complete:
        differences = [a['frame'] for a, b in zip(actual, expected) if a != b]
    files = sorted(p.name for p in args.reference.glob('keyframe-*')) + [
        'replay-audio.wav', 'console-flash-final.bin', 'aw-bios-flash-initial.bin']
    binaries = {name: dict(reference=digest(args.reference / name),
                           candidate=digest(args.session / name)) for name in files}
    binary_differences = [name for name, pair in binaries.items() if pair['reference'] != pair['candidate']]
    report = dict(scope='Observed calls in this recorded corpus; zero means not observed, not unreachable. The UNI reference used to prepare the probe does not identify the owner of every call.',
        coverage_valid=True, session=str(args.session), reference=str(args.reference),
        binary_sha256=meta['binary_sha256'], call_trace_sha256=digest(probe),
        session_sha256=digest(args.session / 'session.json'),
        prepared_sections=sorted(meta['uni_probe']['sections']),
        handlers=[dict(nibble=n, address=HANDLERS[n], calls=sum(counts[n].values()),
                       low_byte_modes=dict(counts[n]), callers=dict(callers[n]),
                       first_last_frame=spans.get(n)) for n in HANDLERS],
        replay=dict(complete=complete, frames=len(actual),
                    fields=len(actual[0]) - 2 if actual else 0,
                    different_frame_count=len(differences), first_different_frames=differences[:5],
                    binary_files=binaries, binary_differences=binary_differences,
                    instrumentation_state_equivalent=complete and not differences and not binary_differences))
    args.out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(dict(handlers=report['handlers'], replay_equal=report['replay']['instrumentation_state_equivalent']), indent=2))
    return 0 if report['replay']['instrumentation_state_equivalent'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
