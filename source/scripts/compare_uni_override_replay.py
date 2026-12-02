#!/usr/bin/env python3
"""Accept an explicitly scoped UNI override replay, including positive counters."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compare_arcade_frames import frames
from compare_render_digests import read as renders


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def identity_errors(reference, candidate):
    errors = []
    for key in ('seed', 'rom_sha256', 'initial_console_flash_sha256',
                'initial_aw_bios_flash_sha256'):
        left, right = reference.get(key), candidate.get(key)
        if left is None or right is None or (key != 'seed' and (not left or not right)):
            errors.append('missing initial identity: ' + key)
        elif left != right:
            errors.append('initial identity differs: ' + key)
    return errors


def expected_line_errors(stderr, expected):
    lines = stderr.splitlines()
    return ['missing or duplicate expected log line: ' + line
            for line in expected if lines.count(line) != 1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference', type=Path)
    parser.add_argument('candidate', type=Path)
    parser.add_argument('--render-reference', type=Path, required=True)
    parser.add_argument('--expected-renders', type=int, required=True)
    parser.add_argument('--expect-counter', action='append', required=True, help='name:positive-count')
    parser.add_argument('--address', action='append', required=True)
    parser.add_argument('--expect-log-line', action='append', default=[],
                        help='exact unique counter/origin summary required in candidate stderr')
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    a, b = args.reference, args.candidate
    ma = json.loads((a / 'session.json').read_text(encoding='utf-8'))
    mb = json.loads((b / 'session.json').read_text(encoding='utf-8'))
    if ma['status'] != 'complete' or mb['status'] != 'complete' or ma['binary_sha256'] != mb['binary_sha256']:
        raise ValueError('Completed sessions of the same executable are required')
    expected, actual = list(frames(a / 'events.ndjson')), list(frames(b / 'events.ndjson'))
    complete = len(expected) == len(actual) == ma['max_frames'] == mb['max_frames']
    errors = identity_errors(ma, mb)
    different_frames = [x['frame'] for x, y in zip(expected, actual) if x != y]
    if not complete or different_frames:
        errors.append('frame stream differs or is incomplete')
    names = sorted(p.name for p in a.glob('keyframe-*'))
    final_anchor = f"keyframe-{ma['max_frames'] - 1:010d}"
    if final_anchor + '.ram' not in names or final_anchor + '.cpu.bin' not in names:
        errors.append('final RAM/CPU snapshot pair is missing')
    if names != sorted(p.name for p in b.glob('keyframe-*')):
        errors.append('snapshot file sets differ')
    names += ['replay-audio.wav', 'console-flash-final.bin',
              'aw-bios-flash-initial.bin', 'save/aw_bios_flash.bin']
    binaries = {}
    for name in names:
        pair = dict(reference=digest(a / name), candidate=digest(b / name))
        binaries[name] = pair
        if pair['reference'] != pair['candidate']:
            errors.append('binary differs: ' + name)
    pixel_reference = renders(args.render_reference)
    pixel_candidate = renders(b / 'render-digests.csv')
    equal_pixels = len(pixel_reference) == len(pixel_candidate) == args.expected_renders and pixel_reference == pixel_candidate
    if not equal_pixels:
        errors.append('render fingerprints differ or are incomplete')
    stderr = (b / 'stderr.txt').read_text(encoding='utf-8', errors='replace')
    errors.extend(expected_line_errors(stderr, args.expect_log_line))
    counters = {}
    for specification in args.expect_counter:
        name, count = specification.rsplit(':', 1)
        count = int(count)
        if count <= 0:
            raise ValueError('Acceptance requires a positive expected count')
        matches = re.findall(re.escape(name) + r': entries=(\d+) returns=(\d+)', stderr)
        if len(matches) != 1:
            errors.append('missing or duplicate counter: ' + name)
            continue
        entries, returns = map(int, matches[0])
        counters[name] = dict(entries=entries, returns=returns)
        if entries != returns or entries != count:
            errors.append('counter differs: ' + name)
    report = dict(scope='Explicit opt-in acceptance in this recorded corpus; same-runtime regression, not all UNI paths or independent CPU/PVR proof. RAM equality covers the captured snapshots, not every instruction.',
        passed=not errors, control=str(a), candidate=str(b),
        comparator_sha256=digest(Path(__file__)),
        binary_sha256=mb['binary_sha256'], session_sha256=digest(b / 'session.json'),
        control_session_sha256=digest(a / 'session.json'), frames=len(actual),
        reference_events_sha256=digest(a / 'events.ndjson'),
        candidate_events_sha256=digest(b / 'events.ndjson'),
        counter_log_sha256=digest(b / 'stderr.txt'),
        fields=len(actual[0]) - 2 if actual else 0,
        initial_identity_equal=not identity_errors(ma, mb),
        expected_log_lines=args.expect_log_line,
        complete=complete, first_different_frames=different_frames[:5],
        binary_files=binaries, render_frames=len(pixel_candidate), render_digests_equal=equal_pixels,
        render_sha256=digest(b / 'render-digests.csv'),
        reference_render_sha256=digest(args.render_reference), counters=counters, errors=errors)
    if len(args.address) == 1 and len(counters) == 1:
        report['address'] = args.address[0]
        report.update(next(iter(counters.values())))
    else:
        report['addresses'] = args.address
    args.out.write_bytes((json.dumps(report, indent=2) + '\n').encode('utf-8'))
    print(json.dumps(dict(passed=report['passed'], counters=counters, frames=report['frames'],
                          binary_files=len(binaries), render_frames=len(pixel_candidate), errors=errors), indent=2))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
