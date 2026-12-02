#!/usr/bin/env python3
"""Fail-closed replay gate for a versioned Arcade expected.json."""
import argparse
import json
from pathlib import Path
import sys

REQUIRED_ANCHORS = {
    'credit_accepted', 'selection_roster_visible', 'order_complete',
    'actors_created', 'control_enabled', 'ko_events', 'result',
}


def load_events(path):
    frames = []
    with Path(path).open(encoding='utf-8') as stream:
        for number, line in enumerate(stream, 1):
            if not line.strip():
                continue
            try:
                row = json.loads(line)
            except json.JSONDecodeError as exc:
                raise ValueError(f'{path}:{number}: invalid JSON: {exc}') from exc
            if row.get('kind') == 'frame':
                frames.append(row)
    if not frames:
        raise ValueError(f'{path}: no frame records')
    indices = [row.get('frame') for row in frames]
    if any(not isinstance(index, int) for index in indices):
        raise ValueError(f'{path}: frame index missing or not an integer')
    if indices != list(range(indices[0], indices[0] + len(indices))):
        raise ValueError(f'{path}: frame indices are not contiguous')
    return frames


def scene_chain(frames):
    return [
        {'frame': row['frame'], 'scene': f"0x{row['scene']:08x}"}
        for index, row in enumerate(frames)
        if index == 0 or row.get('scene') != frames[index - 1].get('scene')
    ]


def value_at(row, path):
    value = row
    for component in path.split('.'):
        if isinstance(value, list):
            value = value[int(component)]
        else:
            value = value[component]
    return value


def check_anchor(anchor, rows_by_frame):
    name = anchor.get('name')
    if not name:
        raise ValueError('anchor without name')
    status = anchor.get('status')
    if status == 'not_observed':
        if not anchor.get('reason'):
            raise ValueError(f'{name}: not_observed anchor needs a reason')
        return False
    if status != 'observed':
        raise ValueError(f'{name}: unsupported anchor status {status!r}')
    frame = anchor.get('frame')
    row = rows_by_frame.get(frame)
    if row is None:
        raise ValueError(f'{name}: required anchor frame {frame!r} is missing')
    checks = anchor.get('checks')
    if not isinstance(checks, list) or not checks:
        raise ValueError(f'{name}: observed anchor needs checks')
    for check in checks:
        try:
            actual = value_at(row, check['path'])
        except (KeyError, IndexError, TypeError, ValueError) as exc:
            raise ValueError(f"{name}: missing anchor field {check.get('path')!r}") from exc
        if 'equals' in check and actual != check['equals']:
            raise ValueError(
                f"{name} frame {frame}: {check['path']} expected "
                f"{check['equals']!r}, got {actual!r}")
        if 'previous_equals' in check:
            # Edge check: the field must have had this value on the frame before the anchor,
            # so an anchor proves a transition (e.g. 0 -> 1 credit) and not just a level.
            previous = rows_by_frame.get(frame - 1) if isinstance(frame, int) else None
            if previous is None:
                raise ValueError(f'{name}: previous frame {frame - 1} required by '
                                 f"{check['path']!r} is missing")
            try:
                before = value_at(previous, check['path'])
            except (KeyError, IndexError, TypeError, ValueError) as exc:
                raise ValueError(
                    f"{name}: missing anchor field {check['path']!r} on frame {frame - 1}") from exc
            if before != check['previous_equals']:
                raise ValueError(
                    f"{name} frame {frame - 1}: {check['path']} expected "
                    f"{check['previous_equals']!r} before the anchor, got {before!r}")
        if 'length_equals' in check and (
                not isinstance(actual, (list, str)) or len(actual) != check['length_equals']):
            raise ValueError(
                f"{name} frame {frame}: len({check['path']}) expected "
                f"{check['length_equals']}, got {len(actual) if hasattr(actual, '__len__') else actual!r}")
    return True


def derive_credit_anchor(frames):
    """Return the credit_accepted anchor for the first credit increase, or None.

    Uses the authoritative source counters (`credits.source`, guest u16 at 0x8C38C542/544/546):
    the per-side copies are rewritten from them every frame. Fails closed if any frame record
    lacks the field, because a capture from a binary without credit events cannot prove it.
    """
    previous = None
    for row in frames:
        try:
            source = row['credits']['source']
        except (KeyError, TypeError) as exc:
            raise ValueError(
                f"frame {row.get('frame')!r} has no credits.source field; the capture was "
                'made with a runtime that predates credit events') from exc
        if not isinstance(source, list) or len(source) != 3:
            raise ValueError(f"frame {row.get('frame')!r}: credits.source must have 3 entries")
        if previous is not None:
            for index in (0, 1):
                if source[index] > previous[index]:
                    path = f'credits.source.{index}'
                    return {'name': 'credit_accepted', 'status': 'observed',
                            'frame': row['frame'],
                            'checks': [{'path': path, 'equals': source[index],
                                        'previous_equals': previous[index]}]}
        previous = source
    return None


def load_hashes(path):
    samples = {}
    with Path(path).open(encoding='ascii') as stream:
        header = stream.readline().split()
        if header != ['#', 'frame', 'ram', 'vram', 'cpu', 'aram']:
            raise ValueError(f'{path}: unsupported hash header')
        for number, line in enumerate(stream, 2):
            if not line.strip():
                continue
            fields = line.split()
            if len(fields) != 5:
                raise ValueError(f'{path}:{number}: malformed hash row')
            frame = int(fields[0])
            if frame in samples:
                raise ValueError(f'{path}:{number}: duplicate frame {frame}')
            samples[frame] = dict(zip(header[2:], fields[1:]))
    return samples


def verify(expected, run_dir, *, require_complete_anchors=False):
    run_dir = Path(run_dir)
    frames = load_events(run_dir / 'events.ndjson')
    chain = scene_chain(frames)
    if chain != expected.get('scene_chain'):
        mismatch = next((i for i, (a, b) in enumerate(zip(chain, expected.get('scene_chain', [])))
                         if a != b), min(len(chain), len(expected.get('scene_chain', []))))
        raise ValueError(f'scene chain mismatch at transition {mismatch}')

    rows = {row['frame']: row for row in frames}
    anchors = expected.get('anchors')
    if not isinstance(anchors, list) or not anchors:
        raise ValueError('expected.json has no anchors')
    seen_names = set()
    observed = 0
    for anchor in anchors:
        name = anchor.get('name')
        if name in seen_names:
            raise ValueError(f'duplicate anchor {name!r}')
        seen_names.add(name)
        if check_anchor(anchor, rows):
            observed += 1
        elif require_complete_anchors:
            raise ValueError(f"{name}: anchor is explicitly not observed: {anchor['reason']}")
    missing_anchors = REQUIRED_ANCHORS - seen_names
    unexpected_anchors = seen_names - REQUIRED_ANCHORS
    if missing_anchors or unexpected_anchors:
        raise ValueError(
            f'anchor inventory mismatch: missing={sorted(missing_anchors)}, '
            f'unexpected={sorted(unexpected_anchors)}')

    expected_hashes = expected.get('state_hashes')
    if not isinstance(expected_hashes, list) or not expected_hashes:
        raise ValueError('expected.json has no state_hashes')
    actual_hashes = load_hashes(run_dir / 'state-hash.txt')
    for sample in expected_hashes:
        frame = sample.get('frame')
        actual = actual_hashes.get(frame)
        if actual is None:
            raise ValueError(f'state hash sample at required frame {frame!r} is missing')
        wanted = sample.get('hashes')
        if not isinstance(wanted, dict) or actual != wanted:
            raise ValueError(f'state hash mismatch at frame {frame}: expected {wanted}, got {actual}')
    return {'frames': len(frames), 'scene_transitions': len(chain),
            'observed_anchors': observed,
            'unobserved_anchors': len(anchors) - observed,
            'hash_checkpoints': len(expected_hashes)}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--expected', type=Path,
                        help='expected.json to verify against (required unless --print-credit-anchor)')
    parser.add_argument('--run', type=Path, required=True,
                        help='directory containing events.ndjson and state-hash.txt')
    parser.add_argument('--require-complete-anchors', action='store_true',
                        help='fail if expected.json declares any anchor not observed')
    parser.add_argument('--print-credit-anchor', action='store_true',
                        help='print the credit_accepted anchor derived from the run and exit')
    args = parser.parse_args(argv)
    if args.print_credit_anchor:
        try:
            anchor = derive_credit_anchor(load_events(args.run / 'events.ndjson'))
        except (OSError, ValueError) as exc:
            print(f'FAIL: {exc}', file=sys.stderr)
            return 1
        if anchor is None:
            print('FAIL: no credit increase found in this run', file=sys.stderr)
            return 1
        print(json.dumps(anchor, indent=2))
        return 0
    if args.expected is None:
        parser.error('--expected is required unless --print-credit-anchor is given')
    try:
        expected = json.loads(args.expected.read_text(encoding='utf-8'))
        if expected.get('schema_version') != 1:
            raise ValueError('unsupported expected.json schema_version')
        result = verify(expected, args.run,
                        require_complete_anchors=args.require_complete_anchors)
    except (OSError, json.JSONDecodeError, ValueError) as exc:
        print(f'FAIL: {exc}', file=sys.stderr)
        return 1
    print('PASS: ' + json.dumps(result, sort_keys=True))
    if result['unobserved_anchors']:
        print(f"LIMIT: {result['unobserved_anchors']} declared anchors are outside "
              "this capture; use --require-complete-anchors for full-scope acceptance.")
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
