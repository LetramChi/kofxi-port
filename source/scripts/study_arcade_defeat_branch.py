#!/usr/bin/env python3
"""Index what a forced arcade run does after a combat, without labelling the result.

Reads the capture directories written by `scripts/run_recomp_arcade.py` and reports, per
capture: the scene chain unpacked into its two words, the live-character inventory per side
(member entries and the frames a member's signed health crosses to zero or below), the fight
boundaries, and the active-point health control's own log (`KOFXI_POINT_HEALTH`, written to
`stderr.txt`). It does not infer a winner: the point of the tool is to leave the result of a
combat as an observable (which scene follows which chain) instead of a label.
"""
import argparse
import json
from pathlib import Path

COMBAT_WORD = 0x0303


def signed16(value):
    return (value & 65535) - (65536 if value & 32768 else 0)


def read_control(path):
    """The control writes one JSON object per applied frame to stderr.txt."""
    applied, effective, points = 0, [], set()
    first_frame = last_frame = None
    log = path / 'stderr.txt'
    if not log.is_file():
        return None
    for line in log.open():
        if '"kind":"point_health_override"' not in line:
            continue
        try:
            row = json.loads(line)
        except ValueError:
            continue
        applied += 1
        points.add(row['point'])
        if first_frame is None:
            first_frame = row['frame']
        last_frame = row['frame']
        if row['before'] != row['after']:
            effective.append({'frame': row['frame'], 'point': row['point'],
                              'before': row['before'], 'after': row['after'],
                              'address': row['address']})
    if not applied:
        return None
    return {'applied_frames': applied, 'first_frame': first_frame, 'last_frame': last_frame,
            'points': sorted(points), 'effective_writes': len(effective),
            'first_effective': effective[:5], 'last_effective': effective[-3:]}


def dispatch_trace(directory, limit=200):
    """The scene/callback stores a `--trace-scene-dispatches` run leaves in its probe log.

    Only the events that name the code which writes or registers a scene screen are kept: the whole
    probe log carries hundreds of thousands of unrelated tramo entries, and the value here is the
    handful of stores that decide the outcome.
    """
    log = directory / 'uni-probe' / 'events.ndjson'
    if not log.is_file():
        return None
    fields = ('kind', 'frame', 'pc', 'caller_return', 'address', 'width_bytes', 'value', 'r4', 'r5')
    out = []
    for line in log.open():
        if '"kind":"scene_' not in line and '"kind":"task_callback' not in line:
            continue
        try:
            row = json.loads(line)
        except ValueError:
            continue
        entry = {k: row[k] for k in fields if k in row}
        for key in ('pc', 'caller_return', 'address', 'value', 'r4', 'r5'):
            if key in entry:
                entry[key] = f"0x{entry[key]:08X}"
        out.append(entry)
        if len(out) >= limit:
            break
    return out


def read_range(directory, limit=400):
    """The main-RAM reads a `KOFXI_UNI_READ_RANGE` run logs, for the addresses it watched.

    The event carries `read_pc`, but the probe writes it as zero unless the read came from a tagged
    instruction ("exact-when-tagged-otherwise-zero"), and the host's own reads of the same range go
    through the same hook, so these rows document the *values* read and not who read them.
    """
    log = directory / 'uni-probe' / 'events.ndjson'
    if not log.is_file():
        return None
    out = []
    for line in log.open():
        if '"kind":"read_range"' not in line:
            continue
        try:
            row = json.loads(line)
        except ValueError:
            continue
        out.append({'frame': row['frame'], 'address': f"0x{row['address']:08X}",
                    'size': row['size'], 'value': row['value'],
                    'read_pc': f"0x{row['read_pc']:08X}", 'pr': f"0x{row['pr']:08X}"})
        if len(out) >= limit:
            break
    return out


def study(directory):
    events = directory / 'events.ndjson'
    if not events.is_file():
        raise SystemExit(f'{directory}: falta events.ndjson')
    scenes, fights, members = [], [], {}
    members_seen = {}
    combat = None
    last = None
    frames = 0
    for line in events.open():
        line = line.strip()
        if not line or '"kind":"frame"' not in line:
            continue
        try:
            row = json.loads(line)
        except ValueError:
            break   # a capture truncated mid-write stops the index here
        frames += 1
        scene = row['scene']
        if last is None or scene != last['scene']:
            if scenes:
                scenes[-1]['last_frame'] = last['frame']
                scenes[-1]['frames'] = last['frame'] - scenes[-1]['first_frame'] + 1
            scenes.append({'scene': scene, 'scene_word_27cb64': scene & 65535,
                           'adjacent_word_27cb66': scene >> 16,
                           'first_frame': row['frame'],
                           'from_previous_word': (last['scene'] & 65535) if last else None,
                           'entry_pc': f"0x{row['pc']:08X}",
                           'result_at_change': row.get('result')})
        # The clock and the time-out flag are sampled per frame by the capture from the same
        # addresses the versus sample publishes; an older capture does not carry them.
        if scene & 65535 == COMBAT_WORD:
            if combat is None:
                combat = {'first_frame': row['frame'], 'clock_first': row.get('clock_real'),
                          'timeover_frames': 0}
                fights.append(combat)
            else:
                combat['last_frame'] = row['frame']
            if row.get('clock_real') is not None:
                combat['clock_last'] = row['clock_real']
            if row.get('timeover') == 1:
                combat['timeover_frames'] += 1
                combat.setdefault('timeover_from', row['frame'])
            if row.get('result') is not None:
                combat['result_last'] = row['result']
        elif combat is not None:
            combat['last_frame'] = row['frame'] - 1
            combat = None
        for actor in row.get('actors', []):
            if actor['side'] > 2 or actor['slot'] > 2:
                continue
            key = (actor['side'], actor['slot'])
            previous = members_seen.get(key)
            state = {k: actor[k] for k in ('object', 'char_id', 'health', 'action')}
            record = members.setdefault(
                f"player{actor['side']}_slot{actor['slot']}",
                {'entries': [], 'downs': []})
            if previous is None or previous['object'] != actor['object']:
                record['entries'].append({'frame': row['frame'], **state})
            elif (signed16(previous['health']) > 0 and signed16(actor['health']) <= 0):
                record['downs'].append({'frame': row['frame'], 'health': signed16(actor['health']),
                                        'action': actor['action']})
            members_seen[key] = actor
        last = row
    if last is None:
        raise SystemExit(f'{directory}: sin muestras de frame')
    scenes[-1]['last_frame'] = last['frame']
    scenes[-1]['frames'] = last['frame'] - scenes[-1]['first_frame'] + 1
    if fights and 'last_frame' not in fights[-1]:
        fights[-1]['last_frame'] = last['frame']
    session = directory / 'session.json'
    metadata = json.loads(session.read_text()) if session.is_file() else {}
    return {'capture': str(directory), 'frames': frames,
            'instrumentation_environment': metadata.get('instrumentation_environment', {}),
            'input_frames': metadata.get('input_frames'),
            'source_session': metadata.get('source_session'),
            'binary_sha256': metadata.get('binary_sha256'),
            'control_log': read_control(directory),
            'dispatch_trace': dispatch_trace(directory),
            'read_range_trace': read_range(directory),
            'scene_chain': scenes, 'fights': fights, 'members': members}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures', type=Path, nargs='+')
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    report = {'captures': [study(path.resolve()) for path in args.captures]}
    args.out.write_text(json.dumps(report, indent=2) + '\n')
    print(f'{args.out}: {len(report["captures"])} capturas')
    for item in report['captures']:
        control = item['control_log']
        print(f'  {item["capture"]}: {item["frames"]} frames, '
              f'{len(item["scene_chain"])} segmentos, control={control and control["applied_frames"]}')


if __name__ == '__main__':
    main()
