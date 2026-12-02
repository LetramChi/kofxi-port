#!/usr/bin/env python3
"""Audit the C1 tier labels of the UNI bodies in decomp/kofxi/src/uni.c.

Read-only. Reports three things, each checked against the source text and the status overlay:

1. T1 bodies whose source calls another addressed body or the Sec4 fallback
   (`uni_sec4_original_call`). The plan defines T1 as "no guest call"; these are candidates to relabel T2
   unless the plan's definition of "guest call" is amended.
2. Bodies that have an address marker and a C definition in uni.c but are not `c_written` in the overlay.
3. Markers whose function cannot be identified unambiguously (stacked comments); these are not counted as
   bodies, so the audit never assigns a neighbour's calls to them.

The scan is textual: it strips comments, pairs each marker with the first function signature below it,
and takes the body as the lines up to the next column-0 `}`. It does not compile the code.

Usage:  python3 scripts/audit_uni_c1_tiers.py [--json OUT]
"""
import argparse
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'decomp' / 'kofxi' / 'src' / 'uni.c'
OVERLAY = ROOT / 'docs' / 'decomp' / 'kofxi' / 'function_status.json'
MARKER = re.compile(r'^/\*\s*(0x8[cC][0-9A-Fa-f]{6})\b')
SIGNATURE = re.compile(
    r'^(?:static\s+)?(?:const\s+)?(?:inline\s+)?(?:uint\d+_t|int\d*_t|int|void|unsigned|float|double)'
    r'\s+([A-Za-z_]\w*)\s*\(')
CALL = re.compile(r'\b([A-Za-z_]\w*)\s*\(')
POINTER_CALL = re.compile(r'calls->\s*(\w+)\s*\(')  # guest-call and poll pointers in UniSec4Calls


def strip_comments(text):
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    return re.sub(r'//[^\n]*', '', text)


def find_bodies(lines):
    """Map each address marker to the function it describes.

    Resolution order (checked against the source, 2026-11-15):
    1. the functions between this marker and the next one: the one whose name contains the address
       suffix, else the first one (a marker often sits above a group of helpers);
    2. stacked markers with no function of their own: the unique function whose name contains the suffix.
    Markers with no resolution are returned as ambiguous and are not counted.
    """
    signatures = [(j, SIGNATURE.match(line).group(1)) for j, line in enumerate(lines) if SIGNATURE.match(line)]
    markers = [(n, MARKER.match(line).group(1).lower())
               for n, line in enumerate(lines) if MARKER.match(line)]
    bodies, ambiguous = {}, []
    for k, (n, address) in enumerate(markers):
        end_marker = markers[k + 1][0] if k + 1 < len(markers) else len(lines)
        suffix = address[-6:]
        region = [(j, name) for j, name in signatures if n <= j < end_marker]
        if region:
            hit = [(j, name) for j, name in region if suffix in name.lower()]
            start, name = hit[0] if hit else region[0]
        else:
            unique = [(j, name) for j, name in signatures if suffix in name.lower()]
            if len(unique) != 1:
                ambiguous.append((address, lines[n][:80]))
                continue
            start, name = unique[0]
        end = start
        while end < len(lines) and lines[end] != '}':
            end += 1
        bodies.setdefault(address, (name, start, end))
    return bodies, ambiguous


def classify(name, body, name_to_address, address):
    """Textual tier proposal: T3 if the body polls, T2 if it calls guest code, else T1.

    Calls through `calls->` pointers (invoke, invoke_nested, invoke_regs) are guest calls; `calls->poll`
    is a poll point. The scan cannot see loops on memory that stand for a poll, so the result is a
    proposal to be reviewed against the per-address report, not a verdict.
    """
    code = strip_comments(body)
    pointers = set(POINTER_CALL.findall(code))
    callees = sorted({c for c in CALL.findall(code) if c in name_to_address and name_to_address[c] != address})
    fallback = 'uni_sec4_original_call(' in code
    poll = 'poll' in pointers or bool(re.search(r'\bpoll\b|\b(?:irq|IRQ)\w*', code))
    if poll:
        tier = 'T3'
    elif callees or fallback or (pointers - {'poll'}):
        tier = 'T2'
    else:
        tier = 'T1'
    return tier, {'calls': callees, 'pointer_calls': sorted(pointers), 'sec4_fallback': fallback, 'poll': poll}


def audit(source=SOURCE, overlay=OVERLAY):
    lines = source.read_text(encoding='utf-8', errors='replace').split('\n')
    status = json.loads(overlay.read_text(encoding='utf-8'))['functions']
    bodies, ambiguous = find_bodies(lines)
    name_to_address = {name: address for address, (name, _, _) in bodies.items()}

    proposals = {}
    for address, (name, start, end) in sorted(bodies.items()):
        body = '\n'.join(lines[start:end + 1])
        tier, evidence = classify(name, body, name_to_address, address)
        proposals[address] = dict(name=name, current=status.get(address, {}).get('tier')
                                  if status.get(address, {}).get('c_written') else None,
                                  proposed=tier, **evidence)

    unclassified = [dict(address=a, name=p['name'],
                         overlay_row='absent' if a not in status else 'no c_written')
                    for a, p in proposals.items() if p['current'] is None]
    t1_with_calls = [dict(address=a, name=p['name'], calls=p['calls'] + p['pointer_calls'],
                          sec4_fallback=p['sec4_fallback'])
                     for a, p in proposals.items()
                     if p['current'] == 'T1' and p['proposed'] != 'T1']
    return {'bodies': len(bodies), 'ambiguous_markers': ambiguous,
            't1_bodies': sum(1 for p in proposals.values() if p['current'] == 'T1'),
            't1_with_calls': t1_with_calls, 'c_without_overlay': unclassified,
            'proposals': proposals}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--json', type=Path, help='also write the full result here')
    args = parser.parse_args(argv)
    result = audit()
    if args.json:
        args.json.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    # the per-address tables are large; the console shows the summary and the two lists
    print(f"bodies with a marker and a C definition: {result['bodies']}")
    print(f"markers not counted as bodies (stacked comments): {len(result['ambiguous_markers'])}")
    print(f"T1 bodies: {result['t1_bodies']}; with calls or Sec4 fallback: {len(result['t1_with_calls'])}")
    for row in result['t1_with_calls']:
        flag = ' +sec4_fallback' if row['sec4_fallback'] else ''
        print(f"  {row['address']} {row['name']} -> {', '.join(row['calls']) or '-'}{flag}")
    changed = [a for a, p in result['proposals'].items() if p['current'] and p['current'] != p['proposed']]
    print(f"existing tiers whose textual proposal differs: {len(changed)} (review; see report)")
    print(f"C-written in source but not c_written in overlay: {len(result['c_without_overlay'])}")
    for row in result['c_without_overlay']:
        print(f"  {row['address']} {row['name']} ({row['overlay_row']})")
    return 0


if __name__ == '__main__':
    sys.exit(main())
