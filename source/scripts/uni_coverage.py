#!/usr/bin/env python3
"""Coverage of a call-graph slice: which reachable guest functions still have no C body.

The generated sources carry every direct call target, so the transitive closure of a set of
seed entry points is exact for direct calls (indirect ones are reported as unknown targets
and left out). Cross-referencing the bodies in decomp/kofxi/src/uni.c and the tracker rows in
docs/decomp/kofxi/progress.md says which reachable functions the plan still owes a body for.

Usage:
    python3 scripts/uni_coverage.py 0x8C075A2C 0x8C06E3A8 --depth 4
"""

import argparse
import re
from pathlib import Path

GEN = Path('build/recomp/games/kofxi/gen')
UNI_C = Path('decomp/kofxi/src/uni.c')
TRACKER = Path('docs/decomp/kofxi/progress.md')


def generated_bodies():
    """address -> (guest start, guest end, body_text) for every generated unit."""
    text = ''
    if (GEN / 'kofxi.cpp').exists():
        text += (GEN / 'kofxi.cpp').read_text(errors='ignore')
    for path in sorted(GEN.glob('kofxi_part_*.cpp')):
        text += path.read_text(errors='ignore')
    marks = []
    for match in re.finditer(r'// fn_([0-9a-f]+): guest (0x[0-9a-f]+)\.\.(0x[0-9a-f]+)', text):
        marks.append((match.start(), int(match.group(1), 16), int(match.group(2), 16), int(match.group(3), 16)))
    marks.sort()
    bodies = {}
    for index, (start, address, low, high) in enumerate(marks):
        end = marks[index + 1][0] if index + 1 < len(marks) else len(text)
        bodies[address] = (low, high, text[start:end])
    return bodies


def recovered():
    """Addresses that already have a body, with every signal the plan accepts.

    Only part of the recovered tree is named `uni_<address>`: the older semantic bodies
    (uni_action_classification, uni_descriptor_opponent_context, ...) are named after what they
    do, so the address alone is not enough - a transcriber that only looks at `uni_<hex>` will
    happily duplicate them. This consults the tracker rows, the runtime override table and the
    prototype comments as well, so the coverage report names the evidence instead of the name.
    """
    bodies = {}
    unifile = UNI_C.read_text() if UNI_C.exists() else ''
    for match in re.finditer(r'^(?:uint32_t|void) (uni_([0-9a-f]+))\(', unifile, re.M):
        bodies[int(match.group(2), 16)] = 'body uni_%s' % match.group(2)
    verified = set()
    if TRACKER.exists():
        for line in TRACKER.read_text().split('\n'):
            match = re.match(r'\| 0x([0-9A-Fa-f]+) \|', line)
            if not match:
                continue
            address = int(match.group(1), 16)
            row = line.split('|')
            name = row[2].strip() if len(row) > 2 else ''
            bodies.setdefault(address, 'tracker row %s' % name)
            if 'verified' in line:
                verified.add(address)
    overrides = Path('recomp/devices/uni_manual.cpp')
    if overrides.exists():
        for match in re.finditer(r'overrides\.push_back\(\{(0x[0-9A-Fa-f]+)u,', overrides.read_text()):
            bodies.setdefault(int(match.group(1), 16), 'runtime override table')
    unih = Path('decomp/kofxi/include/uni.h')
    if unih.exists():
        header = unih.read_text()
        for address in list(bodies):
            if re.search(r'0x%X[^\n]*\*/' % address, header):
                bodies[address] += ' + prototype comment'
    return bodies, verified


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('seeds', nargs='+', help='guest addresses to start from')
    parser.add_argument('--depth', type=int, default=3, help='how many call levels to walk')
    arguments = parser.parse_args()

    bodies = generated_bodies()
    recovered_bodies, verified = recovered()
    have_body = set(recovered_bodies)
    # index every generated unit by the addresses it calls
    calls = {}
    for address, (start, end, text) in bodies.items():
        targets = set()
        for match in re.finditer(r'call_guest_direct\(c, m, (0x[0-9a-f]+)u,', text):
            targets.add(int(match.group(1), 16))
        for match in re.finditer(r'mov\.l 0x[0-9a-f]+,r\d+\s*\n\s*// 0x[0-9a-f]+: jsr @', text):
            pass
        calls[address] = targets

    frontier = [int(seed, 16) for seed in arguments.seeds]
    seen = set(frontier)
    missing, indirect = [], []
    for level in range(arguments.depth):
        nxt = []
        for address in frontier:
            if address not in bodies:
                continue
            text = bodies[address][2]
            if re.search(r'call_guest_indirect\(c, m,', text):
                indirect.append(address)
            for target in sorted(calls.get(address, ())):
                if target in seen:
                    continue
                seen.add(target)
                nxt.append(target)
                if target in bodies and target not in have_body:
                    missing.append((level + 1, target, bodies[target][0], bodies[target][1]))
        frontier = nxt

    print('reachable: %d functions within %d levels of %s' % (len(seen), arguments.depth,
          ', '.join(hex(s) for s in (int(x, 16) for x in arguments.seeds))))
    print('without a C body: %d; with a body: %d; of those verified: %d'
          % (len(missing), len(seen & have_body), len(seen & verified)))
    for address in sorted(seen & have_body):
        print('  covered 0x%X via %s' % (address, recovered_bodies[address]))
    for level, address, start, end in sorted(missing):
        print('  level %d  0x%X  %d bytes (%d instructions)' % (level, address, end - start, (end - start) // 2))
    if indirect:
        print('functions containing indirect calls (targets not enumerable statically):')
        for address in sorted(set(indirect)):
            print('  0x%X' % address)


if __name__ == '__main__':
    main()
