#!/usr/bin/env python3
"""Compare controlled versus captures of one action; report observed counters only."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def analyze(path, action):
    scenario = json.loads((path / 'scenario.json').read_text())
    native = json.loads((path / 'uni-probe' / 'analysis.json').read_text())
    if scenario.get('status') != 'complete' or scenario.get('returncode') != 0:
        raise ValueError(f'{path}: versus incomplete')
    if native.get('capture_returncode') != 0 or native.get('byte_mismatches') != [] or native['counts'].get('truncated', 0):
        raise ValueError(f'{path}: UNI capture is incomplete or mismatched')
    if digest(path / 'uni-probe' / 'events.ndjson') != native['trace_sha256']:
        raise ValueError(f'{path}: UNI trace changed after analysis')
    events_path = path / 'events.ndjson'
    events = [json.loads(line) for line in events_path.read_text().splitlines()]
    samples = [e for e in events if e['kind'] == 'sample']
    if not samples or samples[0]['fight_frame'] != 0:
        raise ValueError(f'{path}: missing initial combat sample')
    for i, sample in enumerate(samples):
        if sample['fight_frame'] != i or len(sample['players']) != 2:
            raise ValueError(f'{path}: missing/nonconsecutive combat samples')
        if any(not p['object'] for p in sample['players']):
            raise ValueError(f'{path}: actor identity missing during combat')
    observed = [e['fight_frame'] for e in samples if e['players'][0]['actionID'] == action]
    if not observed:
        raise ValueError(f'{path}: requested action not observed')
    attacks = {e['players'][0]['actionID'] for e in samples} - {0, 1, action}
    if attacks:
        raise ValueError(f'{path}: additional P1 actions {sorted(attacks)}')
    initial = samples[0]['players'][1]
    counters = {}
    for field in ('health', 'stun', 'guard'):
        values = [e['players'][1][field] for e in samples]
        changes = [e['fight_frame'] for e in samples if e['players'][1][field] != initial[field]]
        counters[field] = dict(initial=initial[field], minimum=min(values), final=values[-1],
                               decrease=initial[field]-min(values), first_change=changes[0] if changes else None)
    health, stun, guard = (counters[k]['decrease'] for k in ('health', 'stun', 'guard'))
    outcome = 'hit' if health > 0 and guard == 0 else 'block' if health == 0 and guard > 0 else 'whiff' if health == stun == guard == 0 else 'unclassified'
    # Counters classify an observation; they do not locate damage fields in the UNI.
    return dict(path=str(path), outcome=outcome, action_id=action,
                observed_action_frames=dict(first=observed[0], last=observed[-1], count=len(observed)),
                initial_player_counters=[{key:p[key] for key in ('health','stun','guard')} for p in samples[0]['players']],
                counters=counters, defender_actions=dict(Counter(str(e['players'][1]['actionID']) for e in samples)),
                seed=scenario['seed'], teams=scenario['teams'], orders=scenario['orders'], leaders=scenario['leaders'],
                binary_sha256=scenario['binary_sha256'], uni_sha256=native['source_sha256'],
                versus_events_sha256=digest(events_path), uni_trace_sha256=native['trace_sha256'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--action', type=int, required=True)
    parser.add_argument('--trial', action='append', required=True, help='Expected outcome=artifact directory; repeat for whiff/hit/block')
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    rows = []
    for value in args.trial:
        expected, sep, path = value.partition('=')
        if not sep or expected not in ('whiff', 'hit', 'block'):
            parser.error('--trial must be whiff=path, hit=path or block=path')
        row = analyze(Path(path), args.action)
        row['expected_outcome'] = expected
        rows.append(row)
    conditions = ('seed', 'teams', 'orders', 'leaders', 'binary_sha256', 'uni_sha256', 'initial_player_counters')
    consistent = all(all(row[key] == rows[0][key] for key in conditions) for row in rows)
    complete = consistent and {row['outcome'] for row in rows} == {'whiff', 'hit', 'block'} and all(row['outcome'] == row['expected_outcome'] for row in rows)
    report = dict(status='observed-controlled-triad' if complete else 'incomplete-triad', action_id=args.action,
                  shared_conditions=consistent, trials=rows,
                  limitations=['Counter changes are observations for these teams and conditions, not universal move parameters.',
                               'Scheduler/versus samples do not identify the exact collision instruction.',
                               'Action sample duration is not hitstun or blockstun duration.',
                               'UNI field attribution still requires its runtime consumer.'])
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2)+'\n')
    for row in rows:
        print(row['expected_outcome'], '->', row['outcome'], {k: v['decrease'] for k,v in row['counters'].items()})
    print(report['status'], args.out)
    return 0 if complete else 2


if __name__ == '__main__':
    raise SystemExit(main())
