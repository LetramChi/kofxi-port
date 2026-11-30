#!/usr/bin/env python3
"""Correlate exact queue stores and send/completion counters in a native replay."""
import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--replay', type=Path, required=True)
    parser.add_argument('--comparison', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    comparison = json.loads(args.comparison.read_text())
    if comparison['status'] != 'complete' or comparison['difference_counts']:
        raise ValueError('Replay comparison must be complete and unchanged')
    probe = args.replay / 'uni-probe/events.ndjson'
    events = [json.loads(line) for line in probe.open()]
    events = [event for event in events if event['kind'].startswith('request_')]
    latest_enqueue = {}
    matched_packets = []
    unmatched_packets = []
    batches = []
    pending_packets = []
    prepared_batch = None
    sends = {}
    completed = []
    completion_entries = {}
    for index, event in enumerate(events):
        event = dict(event, sequence=index)
        kind = event['kind']
        if kind == 'request_enqueue_ready' and event['entry_valid']:
            latest_enqueue[event['entry']] = event
        elif kind == 'request_consumer_entry':
            pending_packets = []
        elif kind == 'request_packet_opcode_store':
            enqueue = latest_enqueue.pop(event['entry'], None)
            match = {'packet': event, 'enqueue': enqueue}
            if enqueue and (enqueue['opcode'] & 255) == event['value']:
                matched_packets.append(match)
            else:
                unmatched_packets.append(match)
            pending_packets.append(match)
        elif kind == 'request_sender_entry':
            prepared_batch = {'sender_entry': event, 'packets': pending_packets[:],
                              'output_count_at_entry': event['output_count_before_store']}
        elif kind == 'request_send_counter_store':
            if event['address'] != event['system'] + 40 or not event['system_valid']:
                raise ValueError('Unexpected send-counter target')
            batch = dict(prepared_batch or {}, send_counter=event)
            batches.append(batch)
            sends[(event['system'], event['value'])] = batch
        elif kind == 'request_completion_entry':
            completion_entries[event['system']] = event
        elif kind == 'request_completion_counter_store':
            if event['address'] != event['system'] + 44 or not event['system_valid']:
                raise ValueError('Unexpected completion-counter target')
            batch = sends.get((event['system'], event['value']))
            if batch and batch['send_counter']['sequence'] < event['sequence']:
                completed.append({'send': batch, 'completion_entry': completion_entries.get(event['system']),
                                  'completion_counter': event,
                                  'scope': 'Same system and equal send/completion counters in event order; receiver opcode execution not established'})
        elif kind == 'request_output_count_clear':
            if event['address'] != event['system'] + 12 or event['value'] != 0:
                raise ValueError('Unexpected output-count clear')
            match = next((record for record in reversed(completed)
                          if record['completion_counter']['system'] == event['system']), None)
            if match:
                match['output_count_clear'] = event
    paths = [probe, args.comparison, args.replay/'session.json', Path(__file__), Path('recomp/devices/uni_probe.cpp')]
    args.out.write_text(json.dumps({
        'frames_compared': comparison['frames_compared'], 'difference_counts': comparison['difference_counts'],
        'event_counts': Counter(event['kind'] for event in events),
        'enqueued_opcodes': Counter(str(event['opcode']) for event in events if event['kind'] == 'request_enqueue_ready'),
        'packet_opcodes': Counter(str(event['value']) for event in events if event['kind'] == 'request_packet_opcode_store'),
        'matched_packets': matched_packets, 'unmatched_packets': unmatched_packets,
        'send_batches': batches, 'matched_completion_counters': completed,
        'opcode18_matched_packets': [match for match in matched_packets if match['packet']['value'] == 18],
        'hashes': {str(path): hashlib.sha256(path.read_bytes()).hexdigest() for path in paths},
        'limits': ['Native execution only; recovered C not activated',
                   'Probe window 7300..7399; unmatched earlier enqueues/completions may lie outside window',
                   'Matched packets identify queue-slot/opcode movement, not receiver interpretation',
                   'Counter correlation does not prove per-request acknowledgement',
                   'Frame-field comparison is not whole RAM/CPU/IRQ equivalence'],
    }, indent=2) + '\n')
    print(f'Events {len(events)}; matched packets {len(matched_packets)}; unmatched {len(unmatched_packets)}; sends {len(batches)}; matched completion counters {len(completed)}')


if __name__ == '__main__':
    main()
