#!/usr/bin/env python3
import json
with open('memorysnapshots/sessions/framecap_20260408_201428/framecap_log.ndjson') as f:
    frames = [json.loads(line) for line in f]

print(f'Total frames: {len(frames)}')

# Find frames with camera movement (indicates active gameplay)
active = [i for i, fr in enumerate(frames) if fr.get('pages', 0) > 0]
print(f'Frames with changes: {len(active)}')

# Sample some frames
for i in [50, 100, 200, 500, 1000, 1840, 1850, 2050, 2360]:
    if i < len(frames):
        fr = frames[i]
        print(f'Frame {i}: pages={fr.get("pages",0)} delta_kb={fr.get("delta_kb",0):.1f} cam={fr.get("cam",[])}')
