#!/usr/bin/env python3
"""Summarise one soak run: frame deadlines, audio, memory and guest counters."""
import argparse
import csv
import json
import math
import re
from pathlib import Path


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(len(ordered) * fraction) - 1)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    args = parser.parse_args()
    directory = args.directory
    events = [json.loads(line) for line in (directory / 'events.ndjson').read_text().splitlines()]
    ready = next(event['frame'] for event in events if event['kind'] == 'ready')
    complete = any(event['kind'] == 'complete' for event in events)
    errors = [event['message'] for event in events if event['kind'] == 'error']
    rows = list(csv.DictReader((directory / 'frames.csv').open()))
    intervals, previous = [], None
    for row in rows:
        frame, ns = int(row['frame']), int(row['host_nanoseconds'])
        if previous is not None and frame > ready:
            intervals.append((ns - previous) / 1e6)
        previous = ns
    log = (directory / 'run.log').read_text()
    audio = next((line for line in log.splitlines()
                  if line.startswith('audio: ') and 'samples played' in line), '')
    timing = next((line for line in log.splitlines() if line.startswith('window timing')), '')
    top = sorted(zip(intervals, range(len(intervals))), reverse=True)[:5]
    report = dict(complete=complete, errors=errors, ready=ready,
                  combat_frames=len(intervals),
                  p50_ms=percentile(intervals, .5), p99_ms=percentile(intervals, .99),
                  max_ms=max(intervals) if intervals else None,
                  over_20ms=sum(ms > 20 for ms in intervals),
                  over_33ms=sum(ms > 33 for ms in intervals),
                  worst=[round(ms, 2) for ms, _ in top],
                  audio=audio.strip(), timing=timing.strip(),
                  rss_max=parse_time(directory / 'time.txt'))
    print(json.dumps(report, indent=2))
    (directory / 'soak.json').write_text(json.dumps(report, indent=2) + '\n')


def parse_time(path):
    if not path.exists():
        return None
    text = path.read_text()
    match = re.search(r'(\d+)\s+maximum resident set size', text)
    return int(match.group(1)) if match else None


if __name__ == '__main__':
    main()
