"""Structural audit and retained test output for the entry-only dispatcher C body.

Schema/order checks are not independent ASM or semantic equivalence evidence.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from inventory_a029_dependencies import body_for


def arguments(text, start):
    depth, cursor, parts = 1, start, []
    while depth:
        ch = text[cursor]
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        if ch == ',' and depth == 1 or depth == 0:
            parts.append(text[start:cursor].strip())
            start = cursor + 1
        cursor += 1
    return parts


def sites(text, candidate):
    result = []
    pattern = (r'\b(memory->(?:read_fast|write)|event_(?:read_pair|write_pair))\('
               if candidate else r'\b(m\.(?:read(?:8|16|32)_fast|write(?:8|16|32)_at)|read_pair|write_pair)\(')
    for match in re.finditer(pattern, text):
        name = match[1]
        args = arguments(text, match.end())
        if name.endswith('read_pair'):
            result.append(['pair_read_plain', 64, None])
        elif name.endswith('write_pair'):
            result.append(['pair_write_plain', 64, None])
        elif candidate:
            width = int(args[-1].removesuffix('u'))
            result.append(['read_fast' if name.endswith('read_fast') else 'write_at', width,
                           None if name.endswith('read_fast') else args[1]])
        else:
            width = int(re.search(r'(8|16|32)', name)[0])
            result.append(['read_fast' if '_fast' in name else 'write_at', width,
                           None if '_fast' in name else args[0]])
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated-source', type=Path, required=True)
    parser.add_argument('--c-source', type=Path, required=True)
    parser.add_argument('--helper', type=Path, required=True)
    parser.add_argument('--register-output', type=Path, required=True)
    parser.add_argument('--irq-output', type=Path, required=True)
    parser.add_argument('--ops-output', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    emitted = body_for(args.generated_source.read_text(), 0x8c0a2060)
    emitted = emitted[emitted.index('L_8c0a2060:'):]
    candidate = args.c_source.read_text()
    original_sites, candidate_sites = sites(emitted, False), sites(candidate, True)
    original_calls = re.findall(r'c.pc = (0x[0-9a-f]+u); call_guest_(?:direct|indirect)\(c, m, (0x[0-9a-f]+u|target)', emitted)
    candidate_calls = re.findall(r'regs->pc = (0x[0-9a-f]+u); calls->invoke\(calls->context, (0x[0-9a-f]+u|target)', candidate)
    checks = {'memory_schema_order_PC_width': original_sites == candidate_sites,
              'call_site_target_order': original_calls == candidate_calls,
              'all_66_call_sites': len(candidate_calls) == 66,
              'all_26_returns': candidate.count('regs->pc = regs->pr; return regs->r[0];') == 26,
              'entry_and_backedge_polls': candidate.count('calls->poll(calls->context,') == 2}
    if not all(checks.values()):
        raise ValueError('structural audit failed: ' + repr(checks))
    identity = lambda p: {'path': p.as_posix(), 'sha256': hashlib.sha256(p.read_bytes()).hexdigest()}
    outputs = {k: p.read_text(encoding='utf-8-sig') for k, p in (
        ('registers', args.register_output), ('irq', args.irq_output), ('ops', args.ops_output))}
    if not all('PASS dispatcher_' in text for text in outputs.values()):
        raise ValueError('missing directed test output')
    required = {'registers': {'dispatcher_registers': 465, 'nonreject': 196, 'guards': 3916,
                             'body_call_sites': 31, 'type5_frame_calls': 72,
                             'source_C_all_poll_contexts': 1, 'source_C_device_cycles_G2_raw_scheduler': 1,
                             'interpreter_raw_scheduler_differences': 4, 'interpreter_temporal_acceptance': 0,
                             'all_callees_original': 1, 'runtime_registered': 0},
                'irq': {'dispatcher_irq': 576, 'real_deliveries': 42, 'nonlocal_exits': 18, 'PR0_only': 1,
                        'runtime_registered': 0},
                'ops': {'dispatcher_primitives': 10976, 'same_runtime_only': 1}}
    for kind, expected in required.items():
        summaries = [line for line in outputs[kind].splitlines() if line.startswith('PASS dispatcher_')]
        if len(summaries) != 1:
            raise ValueError('missing/duplicate summary: ' + kind)
        fields = {k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', summaries[0])}
        if any(fields.get(k) != v for k, v in expected.items()):
            raise ValueError('test scope/results changed; audit required: ' + kind)
    if outputs['registers'].count('INTERPRETER_CLOCK descriptor=') != 4:
        raise ValueError('raw interpreter clock divergence evidence incomplete')
    report = {'schema_version': 1, 'generated_source': identity(args.generated_source),
              'c_source': identity(args.c_source), 'helpers': identity(args.helper), 'checks': checks,
              'static_memory_sites': len(candidate_sites), 'memory_sites': candidate_sites,
              'call_sites': candidate_calls, 'outputs': outputs,
              'scope': {'literal_entry_only_transcription': True, 'all_callees_original': True,
                        'not_independent_assembly_or_hardware_review': True,
                        'not_runtime_integrated_or_scenario_accepted': True,
                        'interpreter_raw_scheduler_difference_not_normalized': True}}
    args.out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
    print(json.dumps({'checks': checks, 'static_memory_sites': len(candidate_sites)}, indent=2))


if __name__ == '__main__':
    main()
