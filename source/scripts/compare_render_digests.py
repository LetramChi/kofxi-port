#!/usr/bin/env python3
"""Compare ordered offscreen RGBA frame fingerprints (not vblank/presented frames).

The renderer hashes native u32 pixels with FNV-1a. Equal fingerprints are a
regression check, not a byte-for-byte image export or independent PVR proof.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path


def read(path):
    rows = []
    with path.open(newline='', encoding='ascii') as stream:
        for index, row in enumerate(csv.reader(stream), 1):
            if len(row) != 4:
                raise ValueError(f'{path}:{index}: expected four columns')
            frame, width, height = map(int, row[:3])
            if frame != index or width <= 0 or height <= 0 or len(row[3]) != 16 or \
                    any(c not in '0123456789abcdefABCDEF' for c in row[3]):
                raise ValueError(f'{path}:{index}: invalid frame, size or digest')
            rows.append((frame, width, height, int(row[3], 16)))
    if not rows:
        raise ValueError(f'{path}: empty capture')
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference', type=Path)
    parser.add_argument('candidate', type=Path)
    parser.add_argument('--expected-frames', required=True, type=int)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    a, b = read(args.reference), read(args.candidate)
    differences = [dict(render=i + 1, reference=x, candidate=y)
                   for i, (x, y) in enumerate(zip(a, b)) if x != y]
    complete = len(a) == len(b) == args.expected_frames
    result = dict(scope=__doc__.strip(), expected_frames=args.expected_frames,
                  reference_frames=len(a), candidate_frames=len(b), complete=complete,
                  different_frames=len(differences), first_difference=differences[:1],
                  reference_sha256=hashlib.sha256(args.reference.read_bytes()).hexdigest(),
                  candidate_sha256=hashlib.sha256(args.candidate.read_bytes()).hexdigest(),
                  equal=complete and not differences)
    args.out.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result, indent=2))
    return 0 if result['equal'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
