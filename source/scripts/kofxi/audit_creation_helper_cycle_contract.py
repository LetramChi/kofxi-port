#!/usr/bin/env python3
"""Check creation-helper own cycles against measured real-callee boundaries.

This checks the controlled fixture domain only. It does not activate a runtime
cycle model or prove helper CPU state/IRQ equivalence.
"""
import argparse
import hashlib
import json
from collections import Counter, defaultdict
from pathlib import Path


def own_cycles(row):
    a003 = row['helper'] == 'A003'
    cost = 65 if a003 else 63
    cost += int(row['mode'] != 0)
    cost += 4 if row['descriptor'] & 0x01E08000 else 0
    if not row['pool_full']:
        cost += 68 if a003 else 42
        kind = row['type'] & 0xFFFF
        if kind < 6:
            orientation = [14, 16 if row['descriptor'] & 0x300 else 17,
                           10, 12, 14, 17]
            cost += orientation[kind]
    return cost


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('contract', type=Path)
    p.add_argument('--out', required=True, type=Path)
    args = p.parse_args()
    rows = [json.loads(line) for line in args.contract.read_text().splitlines()]
    if not rows:
        raise ValueError('Empty contract')
    totals, targets = defaultdict(list), Counter()
    for row in rows:
        if row['helper'] not in ('A002', 'A003'):
            raise ValueError('Unknown helper')
        callees = sum(call['callee_cycles'] for call in row['calls'])
        if any(call['callee_cycles'] != call['return']['cycles'] - call['entry']['cycles']
               for call in row['calls']):
            raise ValueError('Invalid callee cycle delta')
        measured = row['total_cycles'] - callees
        expected = own_cycles(row)
        if measured != expected:
            raise ValueError(f'Own cycle mismatch {row["helper"]}: {measured} != {expected}')
        totals[row['helper']].append(row['total_cycles'])
        targets.update(f'0x{call["target"]:08X}' for call in row['calls'])
    result = {
        'status': 'fixture_cycle_contract_passed', 'cases': len(rows),
        'real_callee_boundaries': sum(targets.values()), 'callee_targets': dict(targets),
        'total_cycle_ranges': {h: [min(v), max(v)] for h, v in totals.items()},
        'own_cycle_formula': {
            'base': {'A002': 63, 'A003': 65}, 'mode_nonzero': 1,
            'source_special_mask_01E08000': 4,
            'allocation_success': {'A002': 42, 'A003': 68},
            'recognized_type_cost': {'0': 14, '1': '16 if source & 300 else 17',
                                     '2': 10, '3': 12, '4': 14, '5': 17},
            'unrecognized_type_cost': 0,
        },
        'limitations': ['fixture word=0 and source orientation=2 only',
                        'four descriptors, two modes and eight type words only',
                        'real callee work must still be charged independently',
                        'no helper ABI/IRQ/runtime activation proof'],
        'sha256': {'contract': hashlib.sha256(args.contract.read_bytes()).hexdigest(),
                   'audit_script': hashlib.sha256(Path(__file__).read_bytes()).hexdigest()},
    }
    args.out.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps({k: result[k] for k in ('status', 'cases', 'real_callee_boundaries')}))


if __name__ == '__main__':
    main()
