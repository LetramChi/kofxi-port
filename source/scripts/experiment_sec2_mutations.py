#!/usr/bin/env python3
"""Mutate copied Sec2 words; measure decoded routes, never gameplay effects."""
import argparse
import json
import struct
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'src'))
from pal_uni_parser import UNIFile
from uni_sec2_routes import selected_rows


def experiment(root):
    cases = []
    for path in sorted(root.rglob('*.UNI')):
        uni = UNIFile.parse(path.read_bytes())
        if not all(s in uni.sections for s in (1, 2, 3)):
            continue
        a, b, c = (uni.sections[s].data for s in (1, 2, 3))
        baseline = selected_rows(a, b, c)
        for index in sorted({r['reference']['sec2_index'] for r in baseline if r['status'] == 'within_block1'}):
            for word in (0, 1, 2):
                offset = 104 + index * 6 + word * 2
                copy = bytearray(b)
                original = struct.unpack_from('<H', copy, offset)[0]
                struct.pack_into('<H', copy, offset, original ^ 1)
                changed = selected_rows(a, copy, c)
                affected = [before['sec1_record'] for before, after in zip(baseline, changed) if before != after]
                expected = [r['sec1_record'] for r in baseline if r['status'] == 'within_block1' and r['reference']['sec2_index'] == index] if word == 1 else []
                cases.append({'file': path.name, 'index': index, 'word': word,
                              'offset': offset, 'affected': affected,
                              'passed': affected == expected and len(baseline) == len(changed)})
    return {'cases': cases, 'summary': {'experiments': len(cases),
            'passed': sum(r['passed'] for r in cases),
            'files': len({r['file'] for r in cases})},
            'limit': 'Sensitivity of the static decoder only; no independent runtime validation.'}


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('corpus', type=Path)
    parser.add_argument('--json', type=Path, required=True)
    args = parser.parse_args()
    result = experiment(args.corpus)
    args.json.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result['summary']))
    if not result['cases'] or not all(r['passed'] for r in result['cases']):
        raise SystemExit(1)
