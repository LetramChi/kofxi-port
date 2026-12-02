#!/usr/bin/env python3
"""Run the state-driver differential for a probe directory over every captured entry.

    python3 scripts/uni_verify_probe.py artifacts/uni-probe-8c076eae 0x8C076EAC

The probe writes one RAM image plus a context JSON per snapshot, named
`entry-<first store pc - 2>-<index>`. This tool pairs them with the function's real address,
passes the captured r4..r7 as the mode's arguments and reports PASS/FAIL per entry, with the
harness's first-mismatch lines on failure.
"""

import argparse
import json
import subprocess
import sys
from pathlib import Path

VERIFIER = 'build/recomp/kofxi_verify_uni_scene_transition'
FIRMWARE = 'decrypted/ax3201p01.fmem1.dec'


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('probe_dir')
    parser.add_argument('address', help='function address, e.g. 0x8C076EAC')
    parser.add_argument('--entry', help='entry file prefix, defaults to the first store PC')
    parser.add_argument('--quiet', action='store_true')
    arguments = parser.parse_args()

    address = int(arguments.address, 16)
    probe = Path(arguments.probe_dir)
    prefix = arguments.entry
    if prefix is None:
        # One stem per directory by default: `entry-<store pc - 2>`. A directory that holds several
        # arms has to name the one it means, because guessing would silently verify nothing.
        stems = sorted({p.name.rsplit('-', 1)[0] for p in probe.glob('entry-*.json')})
        if len(stems) != 1:
            sys.exit('expected one entry stem in %s, found %s (use --entry)' % (probe, stems))
        prefix = stems[0]
    elif not prefix.startswith('entry-'):
        prefix = 'entry-' + prefix
    context_paths = sorted(probe.glob('%s-*.json' % prefix))
    if not context_paths:
        sys.exit('no captures in %s for stem %s' % (probe, prefix))

    passed = failed = 0
    for context_path in context_paths:
        context = json.loads(context_path.read_text())
        registers = context['context']['r']
        r4, r5, r6, r7 = (hex(registers[index]) for index in (4, 5, 6, 7))
        completed = subprocess.run([VERIFIER, FIRMWARE, '--state-driver',
                                    str(context_path.with_suffix('.ram')), r4, hex(address), r5, r6, r7],
                                   capture_output=True, text=True, timeout=3600)
        ok = completed.returncode == 0 and 'PASS state-driver' in completed.stdout
        passed += 1 if ok else 0
        failed += 0 if ok else 1
        print('0x%X %s frame %s r4=%s -> %s' % (address, context_path.name, context['frame'], r4,
                                                'PASS' if ok else 'FAIL'))
        if not ok:
            print('   ' + (completed.stdout + completed.stderr).strip().replace('\n', '\n   ')[:800])
    print('0x%X: %d/%d entries pass' % (address, passed, passed + failed))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
