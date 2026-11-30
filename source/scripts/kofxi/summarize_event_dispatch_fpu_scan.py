"""Retain original-only FPSCR/weight-loop probes without claiming C acceptance."""
import argparse
import hashlib
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from summarize_event_dispatch_scan import parse_scan


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scans', type=Path, nargs='+')
    parser.add_argument('--snapshot', type=Path, required=True)
    parser.add_argument('--generated-source', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    profiles = {}
    descriptors = {(mask << 20) | 0x100 for mask in range(1, 16)}
    for path in args.scans:
        profile = parse_scan(path)
        mode = profile['summary']['FPSCR']
        if mode not in (0, 1 << 19, 1 << 20, (1 << 19) | (1 << 20)) or str(mode) in profiles:
            raise ValueError('duplicate/unexpected FPSCR profile')
        if {int(p['descriptor'], 16) for p in profile['probes']} != descriptors:
            raise ValueError('weight-mask coverage incomplete')
        for probe in profile['probes']:
            mask = (int(probe['descriptor'], 16) >> 20) & 15
            first = (mask & -mask).bit_length()
            if int(probe['fpscr'], 16) != mode or probe['loop_entries'] != first or probe['fmacs'] != 1:
                raise ValueError('FPU mode/active-loop execution not established')
        summary = profile['summary']
        if any(summary[k] != 1 for k in ('core_System_reset_devices', 'real_G2_reset', 'real_Holly_PVR_DMAC_reset')):
            raise ValueError('real device profile missing')
        if summary['limited'] or summary['faulted'] or summary['probes'] != 15:
            raise ValueError('incomplete original execution; retain failures separately')
        profiles[str(mode)] = profile
    if len(profiles) != 4:
        raise ValueError('all four PR/SZ combinations required')
    identity = lambda p: {'path': p.as_posix(), 'sha256': hashlib.sha256(p.read_bytes()).hexdigest()}
    report = {'schema_version': 1, 'snapshot': identity(args.snapshot), 'generated_source': identity(args.generated_source),
              'profiles': profiles, 'scope': {'original_instructions_only': True, 'synthetic_initial_CPU_and_descriptor': True,
              'reset_real_devices_not_captured': True, 'descriptor_type': 1, 'weight_masks': list(range(1, 16)),
              'PR1_SH4_encoding_validity_not_claimed': True, 'no_C_comparison_or_runtime_acceptance': True}}
    args.out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
    print(json.dumps({k: p['summary'] for k, p in profiles.items()}, indent=2))


if __name__ == '__main__':
    main()
