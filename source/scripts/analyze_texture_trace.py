#!/usr/bin/env python3
"""Join a texture trace with the versus frame log: cost per frame and first uses.

The trace records one row per texture request with the render serial, so the
render index maps to a guest frame through frames.csv. First uses are reported
with their guest and fight frame, because "it appears out of nowhere" means a
first decode during combat rather than during a load.
"""
import argparse
import bisect
import csv
import json
from pathlib import Path


def load_frames(path):
    rows = []
    with path.open() as stream:
        for row in csv.DictReader(stream):
            rows.append((int(row['frame']), int(row['host_nanoseconds'])))
    return rows


def frame_for_render(frames, render):
    # The renderer runs once per presented frame; the first data frame is render 1.
    index = min(max(render - 1, 0), len(frames) - 1)
    return frames[index][0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='directorio con textures.csv, frames.csv y events.ndjson')
    parser.add_argument('--threshold-ms', type=float, default=1.0)
    args = parser.parse_args()
    directory = args.directory
    frames = load_frames(directory / 'frames.csv')
    events = [json.loads(line) for line in (directory / 'events.ndjson').read_text().splitlines()]
    ready = next((event['frame'] for event in events if event['kind'] == 'ready'), None)
    if ready is None:
        raise SystemExit('events.ndjson has no ready event')
    with (directory / 'textures.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    for row in rows:
        row['frame'] = frame_for_render(frames, int(row['render']))
        row['total'] = float(row['total_ms'])
        row['first'] = False
    seen = {}
    for row in rows:
        key = (row['tcw'], row['tsp'])
        if key not in seen:
            seen[key] = row
            row['first'] = True
    expensive = [row for row in rows if row['total'] >= args.threshold_ms]
    first = [row for row in expensive if row['first']]
    per_frame = {}
    for row in rows:
        per_frame[row['frame']] = per_frame.get(row['frame'], 0.0) + row['total']
    worst = sorted(per_frame.items(), key=lambda item: item[1], reverse=True)[:10]
    combat = [row for row in first if row['frame'] >= ready]
    report = dict(ready_frame=ready, requests=len(rows), expensive=len(expensive),
                  expensive_ms=round(sum(row['total'] for row in expensive), 3),
                  first_uses=len(first), first_use_ms=round(sum(row['total'] for row in first), 3),
                  first_uses_in_combat=len(combat),
                  first_use_combat_ms=round(sum(row['total'] for row in combat), 3),
                  worst_frames=[dict(frame=frame, fight_frame=frame - ready, decode_ms=round(ms, 3))
                                for frame, ms in worst],
                  combat_first_uses=[
                      dict(fight_frame=row['frame'] - ready, width=int(row['width']),
                           height=int(row['height']), format=int(row['format']),
                           vq=int(row['vq']), mip=int(row['mip']), decode_ms=round(row['total'], 3),
                           address=int(row['address']))
                      for row in combat])
    print(json.dumps(report, indent=2))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
