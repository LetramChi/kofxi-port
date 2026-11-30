#!/usr/bin/env python3
"""Compare Arcade samples and inventory exact scene-dispatch probe events."""
import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path


def rows(path):
    with path.open() as stream:
        for line in stream:
            yield json.loads(line)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--replay', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    source_path, replay_path = args.source/'events.ndjson', args.replay/'events.ndjson'
    reference = {r['frame']: r for r in rows(source_path) if r['kind'] == 'frame'}
    fields = ('input_p1', 'input_p2', 'pad1', 'scene', 'scene_counter', 'fighters', 'actors')
    differences, transitions = Counter(), []
    first_difference, previous, count = None, None, 0
    for row in rows(replay_path):
        if row['kind'] != 'frame':
            continue
        frame = row['frame']
        expected = reference[frame]
        for field in fields:
            if row[field] != expected[field]:
                differences[field] += 1
                if first_difference is None:
                    first_difference = {'frame': frame, 'field': field}
        if previous is None or row['scene'] != previous['scene']:
            transitions.append({'frame': frame, 'scene_raw': row['scene'],
                                'scene_word': row['scene'] & 65535,
                                'source_scene_raw': expected['scene']})
        previous = row
        count += 1
    probe_path = args.replay/'uni-probe/events.ndjson'
    events = [r for r in rows(probe_path) if r['kind'].startswith(('scene_', 'task_callback', 'request_'))]
    dispatch_stores = [r for r in events if r['kind'] in ('task_callback_register', 'task_callback_restore')
                       and 0x8C0CD9C4 <= r['caller_return'] < 0x8C0CDB6E]
    session_path = args.replay/'session.json'
    session = json.loads(session_path.read_text())
    if session['status'] != 'complete':
        raise ValueError('Replay not complete')
    chains = []
    for registration in dispatch_stores:
        if registration['kind'] != 'task_callback_register' or registration['value'] != 0x8C0D1D60:
            continue
        task = registration['address'] - 8
        later = [event for event in events if event['cycles'] > registration['cycles']]
        continuation = next((event for event in later
                             if event['kind'] == 'scene_continuation_entry' and event['r4'] == task), None)
        if continuation is None:
            continue
        # The three consecutive setter stores must have the callback's direct return PC.
        stores = [event for event in later if event['cycles'] > continuation['cycles']
                  and event['kind'] in ('scene_previous_store', 'scene_current_store', 'scene_gate_clear')]
        if len(stores) < 3:
            continue
        previous_store, current_store, gate = stores[:3]
        if ([event['kind'] for event in stores[:3]] !=
            ['scene_previous_store', 'scene_current_store', 'scene_gate_clear'] or
            any(event['caller_return'] != 0x8C0D1D6E for event in stores[:3]) or
            current_store['address'] != 0x8C27CB64 or current_store['value'] != 0x0308 or
            previous_store['address'] != 0x8C27CB66 or
            gate['address'] != 0x8C27CAA4 or gate['value'] != 0):
            continue
        chains.append({'task': task, 'registration': registration, 'continuation_entry': continuation,
                       'setter_stores': stores[:3], 'proof_scope': 'Exact stores and PR for callback 0x8C0D1D60 only'})
    args.out.write_text(json.dumps({
        'status': session['status'], 'frames_compared': count, 'fields_compared': fields,
        'difference_counts': differences, 'first_difference': first_difference,
        'scene_transitions': transitions, 'probe_counts': Counter(r['kind'] for r in events),
        'dispatcher_callback_stores': dispatch_stores, 'probe_events': events,
        'continuation_setter_chains': chains,
        'sha256': {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in
                   [source_path, replay_path, probe_path, session_path]},
        'limits': ['Frame fields compared; no whole CPU/RAM temporal equivalence claim',
                   'PR identifies direct dispatcher caller for these exact store PCs',
                   'Callback stores alone do not prove execution; matched entry/setter chains are separate',
                   'Probe window bounded; callback remainder and CPU/IRQ equivalence not certified']
    }, indent=2) + '\n')
    print(f'{count} frames compared; differences {dict(differences)}; probe events {len(events)}; dispatcher stores {len(dispatch_stores)}')


if __name__ == '__main__':
    main()
