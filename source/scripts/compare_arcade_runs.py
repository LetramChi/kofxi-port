#!/usr/bin/env python3
"""Compara dos sesiones de replay de DreamRecomp frame a frame.

Uso:
    python3 scripts/compare_arcade_runs.py <run-a> <run-b> [--out informe.json]

Compara, por frame, todos los campos de los registros `frame` (inputs, escena,
contadores, ciclos, registros, bancos, especiales, bits FR/XF, fighters y
actors), el hash de cada fichero de keyframe (RAM y CPU) y los recuentos de
eventos de sonda. Emite un JSON con el recuento de diferencias por campo, la
primera diferencia y los keyframes cuyos hashes no coinciden. No interpreta el
resultado: un informe con `difference_counts` vacío y `keyframe_mismatches`
vacío significa que ambas sesiones son indistinguibles en lo observado.
"""
import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path


def load_events(run):
    """Frames and keyframes come from the runner log; a copy of the probe log, when present,
    contributes its instrumented event kinds (mappings, samples, override entries)."""
    frames, keyframes, probes, header = {}, {}, Counter(), None
    probe_log = Path(run) / 'uni-probe-events.ndjson'
    if probe_log.is_file():
        count_probe_kinds(probe_log, probes)
    with (Path(run) / 'events.ndjson').open(encoding='utf-8') as handle:
        for line in handle:
            line = line.strip()
            if not line:
                continue
            record = json.loads(line)
            kind = record.get('kind')
            if kind == 'frame':
                frames[record['frame']] = record
            elif kind == 'keyframe':
                keyframes[record['frame']] = record
            elif kind == 'header':
                header = record
            else:
                probes[kind] += 1
    return frames, keyframes, probes, header


def count_probe_kinds(path, counter):
    with Path(path).open(encoding='utf-8') as handle:
        for line in handle:
            line = line.strip()
            if not line:
                continue
            kind = json.loads(line).get('kind')
            if kind not in ('frame', 'keyframe', 'header'):
                counter[kind] += 1


def digest(path):
    hasher = hashlib.sha256()
    with Path(path).open('rb') as handle:
        for block in iter(lambda: handle.read(1 << 20), b''):
            hasher.update(block)
    return hasher.hexdigest()


def compare_frames(frames_a, frames_b):
    counts, first, compared_fields = Counter(), None, set()
    only_a = sorted(set(frames_a) - set(frames_b))
    only_b = sorted(set(frames_b) - set(frames_a))
    for frame in sorted(set(frames_a) & set(frames_b)):
        a, b = frames_a[frame], frames_b[frame]
        for field in sorted(set(a) | set(b)):
            if field == 'kind':
                continue
            compared_fields.add(field)
            if a.get(field) != b.get(field):
                counts[field] += 1
                if first is None:
                    first = {'frame': frame, 'field': field, 'a': a.get(field), 'b': b.get(field)}
    return counts, first, sorted(compared_fields), only_a, only_b


def compare_keyframes(run_a, run_b, keyframes_a, keyframes_b):
    mismatches, only_a, only_b = [], [], sorted(set(keyframes_b) - set(keyframes_a))
    for frame in sorted(set(keyframes_a) - set(keyframes_b)):
        only_a.append(frame)
    for frame in sorted(set(keyframes_a) & set(keyframes_b)):
        entry_a, entry_b = keyframes_a[frame], keyframes_b[frame]
        for slot in ('ram', 'cpu'):
            name_a, name_b = entry_a.get(slot), entry_b.get(slot)
            if not name_a or not name_b:
                continue
            hash_a, hash_b = digest(Path(run_a) / name_a), digest(Path(run_b) / name_b)
            if hash_a != hash_b:
                mismatches.append({'frame': frame, 'slot': slot, 'a': hash_a, 'b': hash_b})
    return mismatches, only_a, only_b


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('run_a')
    parser.add_argument('run_b')
    parser.add_argument('--out', default=None)
    parser.add_argument('--ignore-probe-kind', action='append', default=[],
                        dest='ignore_probe_kinds', metavar='KIND',
                        help='probe event kind whose count is allowed to differ because it '
                             'records instrumentation of the adapted run (reported separately, '
                             'never hidden)')
    args = parser.parse_args()

    frames_a, keyframes_a, probes_a, header_a = load_events(args.run_a)
    frames_b, keyframes_b, probes_b, header_b = load_events(args.run_b)
    counts, first, fields, frames_only_a, frames_only_b = compare_frames(frames_a, frames_b)
    keyframe_mismatches, keys_only_a, keys_only_b = compare_keyframes(
        args.run_a, args.run_b, keyframes_a, keyframes_b)
    probe_fields = sorted(set(probes_a) | set(probes_b))
    ignored_kinds = set(args.ignore_probe_kinds)
    counted_differences = {name: {'a': probes_a.get(name, 0), 'b': probes_b.get(name, 0)}
                           for name in probe_fields
                           if probes_a.get(name, 0) != probes_b.get(name, 0) and name not in ignored_kinds}
    ignored_differences = {name: {'a': probes_a.get(name, 0), 'b': probes_b.get(name, 0)}
                           for name in probe_fields
                           if probes_a.get(name, 0) != probes_b.get(name, 0) and name in ignored_kinds}
    report = {
        'run_a': str(args.run_a),
        'run_b': str(args.run_b),
        'header_a': header_a,
        'header_b': header_b,
        'frames_compared': len(set(frames_a) & set(frames_b)),
        'frames_only_in_a': frames_only_a,
        'frames_only_in_b': frames_only_b,
        'fields_compared': fields,
        'difference_counts': dict(counts),
        'first_difference': first,
        'keyframes_compared': len(set(keyframes_a) & set(keyframes_b)),
        'keyframe_mismatches': keyframe_mismatches,
        'keyframes_only_in_a': keys_only_a,
        'keyframes_only_in_b': keys_only_b,
        'probe_counts_a': dict(probes_a),
        'probe_counts_b': dict(probes_b),
        'probe_count_differences': counted_differences,
        'probe_count_differences_ignored': ignored_differences,
        'ignored_probe_kinds': sorted(ignored_kinds),
    }
    report['status'] = 'identical' if (not counts and not frames_only_a and not frames_only_b
                                       and not keyframe_mismatches and not keys_only_a
                                       and not keys_only_b
                                       and not report['probe_count_differences']) else 'differs'
    text = json.dumps(report, indent=1, ensure_ascii=False)
    if args.out:
        Path(args.out).write_text(text + '\n', encoding='utf-8')
    print(text)
    return 0 if report['status'] == 'identical' else 1


if __name__ == '__main__':
    raise SystemExit(main())
