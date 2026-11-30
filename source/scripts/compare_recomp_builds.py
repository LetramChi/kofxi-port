#!/usr/bin/env python3
"""Compare the per-frame logical state of two captures taken with different builds.

F7 asks to compare the logical state per frame across architectures and, while only x86-64 is
available, across compilers (gcc against clang). This compares two capture directories written by
`scripts/run_recomp_arcade.py` or `run_recomp_versus.py` field by field and reports what differs:
per-field counts, the first difference with its frame and values, and the scene transitions of both
runs. It normalizes nothing: a field that differs is reported, and only the caller decides whether it
is gameplay-relevant.

The comparison refuses to be vacuously green: both sessions must be `complete`, every requested field
must exist in both captures, the candidate must not end before the reference, and the comparison must
reach `--max-frames` when one is asked for. The captures must be the same scenario, seed, flash and
input script; the builds are expected to differ (that is the point) and both binary hashes are kept.
"""
import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path

# The same frame fields the versus matrix and the scene-trace study compare. Anything sampled by the
# capture is game state, so a build that models sizes, signs, FPU or evaluation order badly shows up
# here; the CPU register file is not compared because the generated code is not required to be
# instruction-identical across compilers.
FIELDS = ('input_p1', 'input_p2', 'pad1', 'scene', 'scene_counter', 'clock_real', 'timeover',
          'result', 'fighters', 'actors')


def frames(path):
    with path.open() as stream:
        for number, line in enumerate(stream, 1):
            line = line.strip()
            if not line:
                continue
            try:
                row = json.loads(line)
            except ValueError:
                raise SystemExit(f'{path}:{number}: linea no parseable (captura truncada?)')
            if row.get('kind') == 'frame':
                yield row


def count_frames(path):
    total = 0
    for _ in frames(path):
        total += 1
    return total


def transitions(path):
    out, previous = [], None
    for row in frames(path):
        if previous is None or row['scene'] != previous:
            out.append({'frame': row['frame'], 'scene': row['scene'],
                        'scene_word_27cb64': row['scene'] & 65535})
            previous = row['scene']
    return out


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def session(directory):
    path = directory / 'session.json'
    if not path.is_file():
        return None
    metadata = json.loads(path.read_text())
    return {'status': metadata.get('status'), 'frames_captured': metadata.get('frames_captured'),
            'binary_sha256': metadata.get('binary_sha256'),
            'instrumentation_environment': metadata.get('instrumentation_environment', {})}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', type=Path, required=True)
    parser.add_argument('--candidate', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--max-frames', type=int, default=0, help='0 = todos los frames comparados')
    parser.add_argument('--fields', default=','.join(FIELDS),
                        help='campos de frame a comparar, separados por comas')
    args = parser.parse_args()
    fields = [field for field in args.fields.split(',') if field]

    reference_path = (args.reference / 'events.ndjson').resolve()
    candidate_path = (args.candidate / 'events.ndjson').resolve()
    for path in (reference_path, candidate_path):
        if not path.is_file():
            raise SystemExit(f'falta {path}')
    sessions = {'reference': session(args.reference), 'candidate': session(args.candidate)}
    for label, meta in sessions.items():
        if meta is None:
            raise SystemExit(f'la captura {label} no trae session.json')
        if meta['status'] != 'complete':
            raise SystemExit(f'la captura {label} no esta completa: status={meta["status"]!r}')

    reference_total = count_frames(reference_path)
    candidate_total = count_frames(candidate_path)
    if not reference_total or not candidate_total:
        raise SystemExit('alguna de las capturas no tiene muestras de frame')
    if args.max_frames and reference_total < args.max_frames:
        raise SystemExit(f'la referencia tiene {reference_total} frames, menos que los '
                         f'{args.max_frames} pedidos: no se puede comparar ese alcance')

    first_reference = next(frames(reference_path))
    first_candidate = next(frames(candidate_path))
    missing = {'reference': [f for f in fields if f not in first_reference],
               'candidate': [f for f in fields if f not in first_candidate]}
    if missing['reference'] or missing['candidate']:
        raise SystemExit(f'faltan campos pedidos: {missing}')

    differences, first = Counter(), None
    count = 0
    candidate = frames(candidate_path)
    for expected in frames(reference_path):
        if args.max_frames and count >= args.max_frames:
            break
        try:
            row = next(candidate)
        except StopIteration:
            raise SystemExit(f'la captura candidata se agota tras {count} frames comparados y la '
                             f'referencia sigue')
        count += 1
        if row['frame'] != expected['frame']:
            raise SystemExit(f'frames desalineados: {row["frame"]} contra {expected["frame"]}')
        for field in fields:
            if row[field] != expected[field]:
                differences[field] += 1
                if first is None:
                    first = {'frame': row['frame'], 'field': field,
                             'reference': expected[field], 'candidate': row[field]}
    if args.max_frames and count != args.max_frames:
        raise SystemExit(f'solo se compararon {count} de los {args.max_frames} frames pedidos')

    report = {
        'frames': {'reference_total': reference_total, 'candidate_total': candidate_total,
                   'compared': count},
        'fields_compared': fields,
        'difference_counts': dict(differences),
        'first_difference': first,
        'scene_transitions': {'reference': transitions(reference_path),
                              'candidate': transitions(candidate_path)},
        'sessions': sessions,
        'sha256': {str(path): digest(path) for path in (reference_path, candidate_path)},
        'limits': ['Solo se comparan los campos muestreados por el evento `frame`.',
                   'No se declara equivalencia de contexto CPU, RAM global, IRQ ni ciclos: dos builds',
                   'del mismo codigo no tienen por que emitir la misma secuencia de instrucciones.',
                   'Las transiciones de escena se listan por separado para localizar la primera'],
    }
    args.out.write_text(json.dumps(report, indent=2) + '\n')
    verdict = 'identicos' if not differences else f'diferencias en {sorted(differences)}'
    print(f'{count} frames comparados ({reference_total} vs {candidate_total}); campos {verdict}')
    if first:
        print(f'  primera diferencia: frame {first["frame"]}, campo {first["field"]}, '
              f'referencia {first["reference"]!r} contra candidata {first["candidate"]!r}')


if __name__ == '__main__':
    main()
