#!/usr/bin/env python3
"""Summarize native UNI contact events without inferring damage fields."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--ram', type=Path, help='Full RAM snapshot for exact Sec3 mapping')
    parser.add_argument('--uni-selector', type=int, help='Character selector for the captured UNI')
    args = parser.parse_args()
    root = args.capture
    scenario = json.loads((root / 'scenario.json').read_text())
    metadata = json.loads((root / 'uni-probe/metadata.json').read_text())
    if scenario.get('status') != 'complete' or metadata.get('returncode') != 0:
        raise SystemExit('capture has not completed successfully')
    origin = metadata.get('origin')
    if origin is None:
        raise SystemExit('capture has no versus origin')
    path = root / 'uni-probe/events.ndjson'
    native = json.loads((root / 'uni-probe/analysis.json').read_text())
    if (native.get('capture_returncode') != 0 or native.get('byte_mismatches') != []
            or native['counts'].get('truncated', 0)
            or native.get('trace_sha256') != digest(path)):
        raise SystemExit('UNI analysis is incomplete, mismatched or stale')
    counts = Counter()
    callbacks, queues, changes = [], [], []
    parameters, accumulators = [], []
    for index, line in enumerate(path.read_text().splitlines()):
        event = json.loads(line)
        kind = event['kind']
        counts[kind] += 1
        if kind in ('external_parameter_result', 'combat_accumulator_write'):
            entry = dict(event, event_index=index, fight_frame=event['frame']-origin)
            (parameters if kind == 'external_parameter_result' else accumulators).append(entry)
        if kind in ('collision_callback_args', 'collision_queue_args'):
            boxes = []
            for number in (1, 2):
                address = event[f'box{number}']
                owner = None
                for player in event['players']:
                    offset = address - player['object'] - 0x314
                    if 0 <= offset < 60 and offset % 10 == 0:
                        owner = dict(object=player['object'], char_selector=player['char_selector'],
                                     actionID=player['actionID'], slot=offset // 10)
                        break
                boxes.append(dict(address=address, bytes=event[f'box{number}_bytes'], owner=owner))
            entry = dict(event_index=index, frame=event['frame'],
                         fight_frame=event['frame'] - origin, pc=event['pc'],
                         caller_return=event['pr'], boxes=boxes,
                         players=event.get('players', []))
            (queues if kind == 'collision_queue_args' else callbacks).append(entry)
        elif kind == 'combat_counter_write':
            # Overlay the store on the old field, including wider/partial writes.
            old = event['old_value']
            raw = bytearray(old.to_bytes(2, 'little'))
            store = event['value'].to_bytes(event['size'], 'little')
            for byte in range(2):
                store_index = event['field_address'] + byte - event['address']
                if 0 <= store_index < len(store):
                    raw[byte] = store[store_index]
            new = int.from_bytes(raw, 'little')
            if old == new:
                continue
            changes.append(dict(event_index=index, frame=event['frame'],
                fight_frame=event['frame'] - origin, pc=event['pc'], caller_return=event['pr'],
                side=event['side'], slot=event['slot'], field=event['field'],
                old_value=old, new_value=new, delta=new-old,
                raw_store=event,
                preceding_queue_event=queues[-1]['event_index'] if queues else None))
    parameter_sources = []
    mapping = None
    if args.ram:
        if args.uni_selector is None:
            parser.error('--ram requires --uni-selector')
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'src'))
        from pal_uni_parser import UNIFile
        raw = Path(metadata['uni']).read_bytes()
        if hashlib.sha256(raw).hexdigest() != metadata['uni_sha256']:
            raise SystemExit('UNI changed since capture')
        section = UNIFile.parse(raw).sections[3].data
        ram = args.ram.read_bytes()
        if len(ram) != 0x1000000:
            raise SystemExit('expected full 16MB RAM snapshot')
        base = ram.find(section)
        if not section or base < 0 or ram.find(section, base+1) >= 0:
            raise SystemExit('Sec3 is missing or ambiguous in RAM snapshot')
        mapping = dict(section=3, guest_base=0x8C000000+base, length=len(section),
                       match='full-bytes', ram_sha256=digest(args.ram), ram_path=str(args.ram))
        start = int.from_bytes(section[:2], 'little')
        for event in parameters:
            if event['selector'] != args.uni_selector:
                continue
            field = event['field_index']
            record = start+18*event['record_index']
            if field>=16 or event['record_address'] != mapping['guest_base']+record:
                raise SystemExit('external parameter record does not match Sec3 subtable zero')
            offset = record+(field^1) if field<14 else record+(14 if field==14 else 16)
            width = 1 if field<14 else 2
            if offset+width>len(section):
                raise SystemExit('parameter outside Sec3')
            value = int.from_bytes(section[offset:offset+width], 'little', signed=field>=10)
            if value & 0xFFFF != event['value_u16']:
                raise SystemExit('parameter result differs from UNI bytes')
            parameter_sources.append(dict(event_index=event['event_index'], section=3,
                record_index=event['record_index'], field_index=field, section_offset=offset,
                width=width, signed=field>=10, value=value))
    report = dict(version=1, capture=str(root), origin=origin,
        binary_sha256=scenario['binary_sha256'], trace_sha256=digest(path),
        uni_sha256=metadata['uni_sha256'], action_ids=sorted({
            player['actionID'] for event in callbacks for player in event['players']
            if player['char_selector']==args.uni_selector if args.uni_selector is not None
        }) if args.uni_selector is not None else sorted({
            player['actionID'] for event in callbacks for player in event['players']}),
        metadata_sha256=digest(root / 'uni-probe/metadata.json'),
        event_counts=dict(counts), callback_candidates=callbacks,
        queued_results=queues, counter_changes=changes,
        external_parameter_results=parameters, accumulator_writes=accumulators,
        sec3_mapping=mapping, parameter_sources=parameter_sources,
        interpretation='Event order and pointer ownership only. A preceding queue event '
                       'does not prove causation or identify a UNI damage field.')
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(dict(event_counts=dict(counts), counter_changes=len(changes),
                          queued_results=len(queues))))


if __name__ == '__main__':
    main()
