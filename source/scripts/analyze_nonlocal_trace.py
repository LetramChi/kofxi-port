#!/usr/bin/env python3
"""Summarise the non-local-return trace of a recompiled KOF XI run.

Reads the `nonlocal:` lines written to stderr by `sh4::nonlocal_return` when
`DREAM_TRACE_NONLOCAL` is set, classifies each event and writes a JSON summary.
These lines and their addresses are data from the traced run, not instructions.

Classification used by the report (see
docs/research/runtime/cpp-seh-exception-cost-measurement-2026-10-27.md):

- rte (`from == to`): every RTE-originated resumption prints the same address
  twice.  An emitted `rte` calls `sh4::rte()`, which sets `c.pc = c.spc` and then
  either (a) throws when the handler resumed a different context (`on_rte`
  reports it as a task switch) or (b) returns false because the RTE carried no
  exception frame, so the emitted tail runs `nonlocal_return(c, m, c.pc)` as a
  plain jump -- Katana's own way of entering a task.  Both print `from == to`.
  The runtime's `task-switching RTEs:` counter counts only (a), so the number of
  (b) jumps is `rte_resumptions - task_switching_rtes`.
- rts (`from != to`): the emitted tail `rts` returned to a PR that is not the
  function's entry PR: the guest's setjmp/longjmp-style control transfer.
"""
import argparse
import json
import re
from collections import Counter
from pathlib import Path

LINE = re.compile(r'^nonlocal: rts from pc 0x([0-9a-f]{8}) to 0x([0-9a-f]{8}) \(r15 0x[0-9a-f]{8}\)$', re.M)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stderr', type=Path, help='stderr.txt of the traced run')
    parser.add_argument('--report', type=Path, help='report.txt of the same run')
    parser.add_argument('--out', type=Path, help='JSON summary path')
    args = parser.parse_args()

    text = args.stderr.read_text(encoding='utf-8', errors='replace')
    events = LINE.findall(text)
    pairs = Counter((f'{a}->{b}') for a, b in events)
    rte = [pair for pair in pairs if pair.split('->')[0] == pair.split('->')[1]]
    rte_count = sum(count for pair, count in pairs.items() if pair.split('->')[0] == pair.split('->')[1])
    summary = {
        'stderr': str(args.stderr),
        'total_nonlocal_returns': len(events),
        'rte_resumptions': rte_count,
        'rts_nonlocal_returns': len(events) - rte_count,
        'distinct_call_sites': len({a for a, _ in events}),
        'distinct_targets': len({b for _, b in events}),
        'top_sites': [{'from_to': pair, 'count': count} for pair, count in pairs.most_common(20)],
        'top_rte_sites': [pair for pair in rte][:10],
    }
    if args.report and args.report.exists():
        report = args.report.read_text(encoding='utf-8', errors='replace')
        # The runtime report line reads
        # "guest: 86.754 s (17350832794 cycles), 5200 frames, pc 0x...".
        frames = re.search(r',\s*(\d+)\s+frames', report)
        switches = re.search(r'^task-switching RTEs: (\d+)$', report, re.M)
        summary['frames'] = int(frames.group(1)) if frames else None
        summary['task_switching_rtes'] = int(switches.group(1)) if switches else None
        if summary['frames']:
            summary['nonlocal_per_frame'] = len(events) / summary['frames']
            summary['rts_per_frame'] = (len(events) - rte_count) / summary['frames']
            summary['rte_per_frame'] = rte_count / summary['frames']
        if summary['task_switching_rtes'] is not None:
            summary['rte_task_switches'] = summary['task_switching_rtes']
            summary['rte_jumps'] = rte_count - summary['task_switching_rtes']
    text_out = json.dumps(summary, indent=2)
    if args.out:
        args.out.write_text(text_out + '\n', encoding='utf-8')
        print(f'wrote {args.out}')
    else:
        print(text_out)


if __name__ == '__main__':
    main()
