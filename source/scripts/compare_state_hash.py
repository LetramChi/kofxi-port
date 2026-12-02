#!/usr/bin/env python3
"""Compare two KOFXI_STATE_HASH logs and report the first divergence.

The log is written by the runtime with KOFXI_STATE_HASH=<file>:
  # frame ram vram cpu aram
  0 <ram> <vram> <cpu> <aram>

Use `--components ram` to compare the guest-RAM hash when one side is a
RAM-only reference log; unselected components are not required or fabricated.

Exit status: 0 if every shared sample matches, 1 if there is a divergence or
the files have no frames in common, 2 on usage/read errors.
"""
import argparse
import json
import pathlib
import sys

DEFAULT_NAMES = ('ram', 'vram', 'cpu')


def load(path):
    names = list(DEFAULT_NAMES)
    rows = {}
    last_frame = None
    for number, line in enumerate(pathlib.Path(path).read_text().splitlines(), 1):
        text = line.strip()
        if not text:
            continue
        if text.startswith('#'):
            parts = text[1:].split()
            if parts and parts[0] == 'frame':
                header_names = parts[1:]
                if not header_names:
                    raise ValueError(f'{path}:{number}: frame header must name at least one component')
                if len(header_names) != len(set(header_names)):
                    raise ValueError(f'{path}:{number}: duplicate component names')
                if last_frame is not None and header_names != names:
                    raise ValueError(f'{path}:{number}: component header changed after samples')
                names = header_names
            continue
        parts = text.split()
        if len(parts) != len(names) + 1:
            raise ValueError(f'{path}:{number}: expected frame {" ".join(names)}')
        try:
            frame = int(parts[0], 0)
        except ValueError as exc:
            raise ValueError(f'{path}:{number}: invalid frame {parts[0]!r}') from exc
        if frame < 0:
            raise ValueError(f'{path}:{number}: frame must be nonnegative')
        if last_frame is not None and frame <= last_frame:
            raise ValueError(f'{path}:{number}: frames must be unique and increasing')
        last_frame = frame
        if any(len(value) != 16 or any(ch not in '0123456789abcdefABCDEF' for ch in value)
               for value in parts[1:]):
            raise ValueError(f'{path}:{number}: hashes must be 16 hex digits')
        rows[frame] = {name: value.lower() for name, value in zip(names, parts[1:])}
    return names, rows


def compare(left, right, min_shared=1, components=None):
    if min_shared < 1:
        raise ValueError('min_shared must be >= 1')
    left_names, left_rows = left
    right_names, right_rows = right
    if components is None:
        names = list(dict.fromkeys([*left_names, *right_names]))
    else:
        names = list(dict.fromkeys(components))
        if not names:
            raise ValueError('at least one component must be selected')
        missing = [name for name in names
                   if name not in left_names or name not in right_names]
        if missing:
            raise ValueError(f'components not present in both logs: {", ".join(missing)}')
    shared = sorted(set(left_rows) & set(right_rows))
    result = {'shared': len(shared),
              'only_left': sorted(set(left_rows) - set(right_rows)),
              'only_right': sorted(set(right_rows) - set(left_rows)),
              'names': names, 'components': {}}
    for name in names:
        left_missing = [frame for frame in shared if name not in left_rows[frame]]
        right_missing = [frame for frame in shared if name not in right_rows[frame]]
        differing = [frame for frame in shared
                     if name in left_rows[frame] and name in right_rows[frame]
                     and left_rows[frame][name] != right_rows[frame][name]]
        result['components'][name] = {
            'differing': len(differing),
            'first': differing[0] if differing else None,
            'missing_left': len(left_missing),
            'missing_right': len(right_missing),
        }
    result['equal'] = len(shared) >= min_shared and not result['only_left'] and not result['only_right'] \
        and all(item['differing'] == 0 and item['missing_left'] == 0
                and item['missing_right'] == 0
                for item in result['components'].values())
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('left', type=pathlib.Path)
    parser.add_argument('right', type=pathlib.Path)
    parser.add_argument('--json', action='store_true', help='machine-readable output')
    parser.add_argument('--min-shared', type=int, default=1,
                        help='minimum shared frames for EQUAL (CI should use 2)')
    parser.add_argument('--components', metavar='NAME[,NAME...]',
                        help='comma-separated hash components (for example: ram)')
    args = parser.parse_args()
    if args.min_shared < 1:
        print('error: --min-shared must be >= 1', file=sys.stderr)
        return 2
    try:
        left, right = load(args.left), load(args.right)
        result = compare(left, right, args.min_shared,
                         None if args.components is None else args.components.split(','))
    except (OSError, ValueError) as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(result, indent=2))
    else:
        print(f'shared frames: {result["shared"]}')
        if result['only_left']:
            print(f'only left: {len(result["only_left"])} frame(s)')
        if result['only_right']:
            print(f'only right: {len(result["only_right"])} frame(s)')
        for name in result['names']:
            item = result['components'][name]
            first = 'none' if item['first'] is None else item['first']
            print(f'{name}: {item["differing"]} differing, first {first}, '
                  f'missing left {item["missing_left"]}/right {item["missing_right"]}')
        print('EQUAL' if result['equal'] else 'DIFFERENT')
    if result['shared'] < args.min_shared:
        print(f'error: only {result["shared"]} shared frame(s); need {args.min_shared}',
              file=sys.stderr)
        return 2
    return 0 if result['equal'] else 1


if __name__ == '__main__':
    sys.exit(main())
