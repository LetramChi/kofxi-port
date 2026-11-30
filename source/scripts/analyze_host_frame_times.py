#!/usr/bin/env python3
"""Analyse vblank wall intervals, checking cycles against the recorded frame anchors.

Local intervals above budget are not dropped frames. Paced window runs include
intentional waits; cumulative drift is measured relative to the first anchor.
"""
from collections import defaultdict
import argparse
import csv
import hashlib
import json
from pathlib import Path


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def percentile(values, fraction):
    ordered = sorted(values)
    index = (len(ordered) - 1) * fraction
    low = int(index)
    return ordered[low] + (ordered[min(low + 1, len(ordered) - 1)] - ordered[low]) * (index - low)


def summarise(intervals):
    if not intervals:
        return None
    wall = [row['wall_ms'] for row in intervals]
    guest_ms = sum(row['guest_ms'] for row in intervals)
    return dict(intervals=len(intervals), wall_seconds=sum(wall) / 1000,
        guest_seconds=guest_ms / 1000, speed_ratio=guest_ms / sum(wall) if sum(wall) else None,
        wall_ms={name: percentile(wall, fraction) for name, fraction in
                 [('min', 0), ('p50', .5), ('p90', .9), ('p95', .95), ('p99', .99), ('max', 1)]},
        intervals_over_guest_budget=sum(row['wall_ms'] > row['guest_ms'] for row in intervals),
        zero_guest_cycle_intervals=sum(row['guest_ms'] == 0 for row in intervals))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('session', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    meta = json.loads((args.session / 'session.json').read_text(encoding='utf-8'))
    identity = meta.get('host_frame_times')
    if meta.get('status') != 'complete' or not identity or not identity.get('frames_captured'):
        raise ValueError('No completed host frame timing capture')
    times_file = args.session / identity['file']
    if digest(times_file) != identity['sha256']:
        raise ValueError('Timing capture hash differs from metadata')
    events = {}
    with (args.session / 'events.ndjson').open(encoding='utf-8') as stream:
        for line in stream:
            row = json.loads(line)
            if row.get('kind') == 'frame':
                if row['frame'] in events:
                    raise ValueError('Duplicate recorded frame')
                events[row['frame']] = row
    with times_file.open(encoding='ascii', newline='') as stream:
        rows = [{key: int(value) for key, value in row.items()} for row in csv.DictReader(stream)]
    if len(rows) != identity['frames_captured'] or not rows:
        raise ValueError('Truncated or empty timing CSV')
    timed = {row['frame']: row for row in rows}
    if len(timed) != len(rows) or set(events) - set(timed):
        raise ValueError('Duplicate timing frame or recorded frames without timing anchors')
    for frame, event in events.items():
        if event['cycles'] != timed[frame]['cycles']:
            raise ValueError(f'Cycle anchor differs at frame {frame}')
    intervals, by_block, by_scene = [], defaultdict(list), defaultdict(list)
    clock = identity['guest_clock_hz']
    for previous, current in zip(rows, rows[1:]):
        if current['frame'] != previous['frame'] + 1 or current['cycles'] < previous['cycles'] or current['host_nanoseconds'] < previous['host_nanoseconds']:
            raise ValueError('Timing stream is not consecutive/monotonic')
        if previous['frame'] not in events or current['frame'] not in events:
            continue
        row = dict(frame=current['frame'], wall_ms=(current['host_nanoseconds'] - previous['host_nanoseconds']) / 1e6,
                   guest_ms=(current['cycles'] - previous['cycles']) * 1000 / clock)
        intervals.append(row)
        by_block[str((row['frame'] // 1000) * 1000)].append(row)
        by_scene[hex(events[row['frame']]['scene'])].append(row)
    selected = [row for row in rows if row['frame'] in events]
    first = selected[0]
    drift = [(row['host_nanoseconds'] - first['host_nanoseconds']) / 1e6 -
             (row['cycles'] - first['cycles']) * 1000 / clock for row in selected]
    result = dict(scope='Observed vblank wall intervals, including host scheduling, capture and any renderer/playback/pacing work. Not exclusive CPU time. Local over-budget intervals are not dropped frames. Prefix before first anchor and tail after last are excluded from interval statistics.',
        binary_sha256=meta['binary_sha256'], timing_sha256=identity['sha256'],
        window='--window' in meta['command'], paced_window='--window' in meta['command'] and '--unthrottled' not in meta['command'],
        playback='--audio' in meta['command'], frames_checked=len(events),
        first_frame=first['frame'], last_frame=selected[-1]['frame'], extra_timing_frames=sorted(set(timed) - set(events)),
        prefix_host_ms=first['host_nanoseconds'] / 1e6, prefix_guest_ms=first['cycles'] * 1000 / clock,
        relative_deadline_drift_ms=dict(end=drift[-1], min=min(drift), max=max(drift)),
        all=summarise(intervals), blocks={name: summarise(values) for name, values in by_block.items()},
        scenes={name: summarise(values) for name, values in by_scene.items()})
    args.out.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: result[key] for key in ['window', 'paced_window', 'playback', 'frames_checked', 'relative_deadline_drift_ms', 'all']}, indent=2))


if __name__ == '__main__':
    main()
