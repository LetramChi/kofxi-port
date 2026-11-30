#!/usr/bin/env python3
"""Audit calls to both complete UNI ROM dispatch tables, counting target aliases once."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compare_arcade_frames import frames


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('session', type=Path)
    p.add_argument('--reference', required=True, type=Path)
    p.add_argument('--rom', required=True, type=Path)
    p.add_argument('--out', required=True, type=Path)
    args = p.parse_args()
    meta = json.loads((args.session / 'session.json').read_text())
    control = json.loads((args.reference / 'session.json').read_text())
    if meta['status'] != 'complete' or control['status'] != 'complete':
        raise ValueError('Both sessions must be complete')
    if meta['binary_sha256'] != control['binary_sha256']:
        raise ValueError('Same executable required')
    rom = args.rom.read_bytes()
    if hashlib.sha256(rom).hexdigest() != '6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657':
        raise ValueError('Expected original mapped program ROM')
    targets = {}
    for table, address in [('low', 0x8c12a7e0), ('primary', 0x8c12a850)]:
        for slot, target in enumerate(struct.unpack_from('<16I', rom, address - 0x8c00ff00)):
            targets.setdefault(target, []).append(dict(table=table, slot=slot))
    if len(targets) != 29 or not (meta.get('uni_probe') or {}).get('calls_only'):
        raise ValueError('Full table calls-only trace required')
    requested = meta.get('instrumentation_environment', {}).get('KOFXI_UNI_TRACE_CALLS', '')
    if {int(x, 16) for x in requested.split(',') if x} != set(targets):
        raise ValueError('Trace target selection differs from ROM tables')
    counts = {a: Counter() for a in targets}
    callers = {a: Counter() for a in targets}
    spans = {}
    trace = args.session / 'uni-probe/events.ndjson'
    last_cycle = -1
    with trace.open(encoding='utf-8') as stream:
        if json.loads(next(stream)).get('scope') != 'all-session-direct-and-indirect-calls':
            raise ValueError('Direct/indirect scope not established')
        for line in stream:
            row = json.loads(line)
            if row.get('kind') != 'guest_call' or row['target'] not in targets:
                continue
            if row['cycles'] < last_cycle:
                raise ValueError('Nonmonotonic call cycles')
            last_cycle = row['cycles']
            a = row['target']
            counts[a][str(row['r6'] & 255)] += 1
            callers[a][hex(row['caller'])] += 1
            spans.setdefault(a, [row['frame'], row['frame']])[1] = row['frame']
    actual = list(frames(args.session / 'events.ndjson'))
    expected = list(frames(args.reference / 'events.ndjson'))
    complete = len(actual) == len(expected) == meta['max_frames'] == control['max_frames']
    differences = [a['frame'] for a, b in zip(actual, expected) if a != b]
    names = sorted(p.name for p in args.reference.glob('keyframe-*'))
    snapshots_equal = names == sorted(p.name for p in args.session.glob('keyframe-*'))
    final = f"keyframe-{meta['max_frames'] - 1:010d}"
    final_present = all(final + suffix in names for suffix in ['.ram', '.cpu.bin'])
    names += ['replay-audio.wav', 'console-flash-final.bin', 'aw-bios-flash-initial.bin', 'save/aw_bios_flash.bin']
    binaries = {name: dict(reference=digest(args.reference / name), candidate=digest(args.session / name)) for name in names}
    binary_differences = [name for name, pair in binaries.items() if pair['reference'] != pair['candidate']]
    passed = complete and not differences and snapshots_equal and final_present and not binary_differences
    report = dict(passed=passed, scope='Observed calls per unique target in this corpus. Primary aliases cannot be distinguished by target alone. Zero means not observed, not unreachable. No independent CPU or global UNI acceptance.',
                  analyzer_sha256=digest(Path(__file__)), rom_sha256=digest(args.rom), binary_sha256=meta['binary_sha256'],
                  session=str(args.session), reference=str(args.reference), session_sha256=digest(args.session / 'session.json'),
                  reference_session_sha256=digest(args.reference / 'session.json'), call_trace_sha256=digest(trace),
                  targets=[dict(address=hex(a), memberships=targets[a], calls=sum(counts[a].values()), r6_low_byte_histogram=dict(counts[a]), callers=dict(callers[a]), first_last_frame=spans.get(a)) for a in sorted(targets)],
                  replay=dict(complete=complete, frames=len(actual), different_frames=differences[:10], different_frame_count=len(differences), snapshot_sets_equal=snapshots_equal, final_snapshot_present=final_present, binary_files=binaries, binary_differences=binary_differences))
    args.out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(dict(passed=passed, targets=[dict(address=t['address'], calls=t['calls']) for t in report['targets']]), indent=2))
    return 0 if passed else 1


if __name__ == '__main__':
    raise SystemExit(main())
