"""One-shot, fail-closed C99 register transcription of the inspected 0A2060 body.

This is not semantic recovery or an independent reference. The checked-in output
is built directly; neither this script nor a binary is needed for its compilation.
Keep the emitted reference unchanged in differential tests, including callees.
"""
import argparse
import hashlib
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from inventory_a029_dependencies import body_for

SOURCE_SHA = 'acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5'


def rewrite_calls(text, name, replacement):
    """Rewrite only a named balanced call, retaining nested argument expressions."""
    pattern = re.compile(r'\b' + re.escape(name) + r'\(')
    while (match := pattern.search(text)) is not None:
        start = match.end()
        depth = 1
        args = []
        cursor = start
        while depth:
            ch = text[cursor]
            if ch == '(':
                depth += 1
            elif ch == ')':
                depth -= 1
            if (ch == ',' and depth == 1) or depth == 0:
                args.append(text[start:cursor].strip())
                start = cursor + 1
            cursor += 1
        text = text[:match.start()] + replacement(args) + text[cursor:]
    return text


def transcribe(raw):
    if hashlib.sha256(raw).hexdigest() != SOURCE_SHA:
        raise ValueError('reference changed: inspect differences before transcription')
    body = body_for(raw.decode().replace('\r\n', '\n'), 0x8c0a2060)
    body = body[body.index('L_8c0a2060:'):]
    # Remove only the entry-only RTS nonlocal check. The live-context adapter
    # captures entry PR and propagates changes, also across nested guest calls.
    body, returns = re.subn(
        r'        const std::uint32_t rts_target = c.pr;\n(.*?)'
        r'        if \(!resume_pc && rts_target != entry_pr\) nonlocal_return\(c, m, rts_target\);\n'
        r'        return;', r'\1        c.pc = c.pr; return c.r[0];', body, flags=re.S)
    if returns != 26:
        raise ValueError('unexpected RTS count')
    body, backedges = re.subn(
        r'if \(c.cycles >= c.next_event\) \{ c.pc = (0x[0-9a-f]+u); deliver_irq\(c, m\); \}',
        r'if (calls->poll) calls->poll(calls->context, \1, fpu);', body)
    if backedges != 1:
        raise ValueError('unexpected backedge polls')
    body, direct = re.subn(r'call_guest_direct\(c, m, (0x[0-9a-f]+u), &\w+\)',
                          r'calls->invoke(calls->context, \1, fpu)', body)
    body, indirect = re.subn(r'call_guest_indirect\(c, m, target\)',
                            r'calls->invoke(calls->context, target, fpu)', body)
    if (direct, indirect) != (65, 1):
        raise ValueError('unexpected callee count')
    for width in (8, 16, 32):
        body = rewrite_calls(body, f'm.read{width}_fast',
                             lambda a, w=width: f'memory->read_fast(memory->context, {a[0]}, {w}u)')
        body = rewrite_calls(body, f'm.write{width}_at',
                             lambda a, w=width: f'memory->write(memory->context, {a[0]}, {a[1]}, {a[2]}, {w}u)')
    for old, new, first in (('read_pair', 'event_read_pair', 'memory'),
                            ('write_pair', 'event_write_pair', 'memory'),
                            ('fmov_pair_load', 'event_pair_load', 'fpu'),
                            ('fmov_pair_store', 'event_pair_store', 'fpu'),
                            ('get_dr', 'event_get_dr', 'fpu'), ('set_dr', 'event_set_dr', 'fpu'),
                            ('addc', 'event_addc', 'regs')):
        body = rewrite_calls(body, old, lambda a, n=new, f=first: f'{n}({f}, ' + ', '.join(a[1:]) + ')')
    body = re.sub(r'static_cast<(?:std::)?(u?int(?:8|16|32|64)_t|float|double)>', r'(\1)', body)
    body = body.replace('std::', '')
    # The C FPU struct stores exact bits. Preserve the original operation type:
    # singles remain float, DR arithmetic remains double, FMAC remains fused.
    def fr_read(value):
        return re.sub(r'c\.fr\[(\d+)\]', r'event_fr(fpu, \1)', value)
    def fr_assignment(match):
        n, op, value = match.groups()
        value = fr_read(value)
        if op != '=':
            value = f'event_fr(fpu, {n}) {op[0]} ({value})'
        return f'event_set_fr(fpu, {n}, {value});'
    body = re.sub(r'c\.fr\[(\d+)\]\s*(=(?!=)|\*=|/=)\s*([^;]+);', fr_assignment, body)
    body = fr_read(body)
    body = re.sub(r'\bf2u\(', 'event_f2u(', body)
    body = re.sub(r'\bu2f\(', 'event_u2f(', body)
    body = re.sub(r'\bftrc\(', 'event_ftrc(', body)
    body = re.sub(r'\bfmac\(', 'fmaf(', body)
    body = re.sub(r'\bshad\(', 'event_shad(', body)
    for field in ('fpscr', 'fpul'):
        body = body.replace('c.' + field, 'fpu->' + field)
    body = re.sub(r'\bc\.', 'regs->', body)
    if any(word in body for word in ('c.', 'm.', 'resume_pc', 'entry_pr', 'static_cast', 'std::', 'call_guest', 'deliver_irq')):
        raise ValueError('untranslated operation or control transfer')
    return ('#include "uni.h"\n#include "uni_a029_event_ops.h"\n#include <stdlib.h>\n\n'
            '/* 0x8C0A2060 | uni_a029_0a2060_regs | lifted\n'
            ' * Checked-in C99 entry-only register/frame/FPU body; not an independent\n'
            ' * semantic reference. All 38 direct targets and the type5 indirect call\n'
            ' * remain explicit live-context callbacks. Frame156, with outgoing pushes.\n'
            ' * Source SHA-256: ' + SOURCE_SHA + '\n'
            ' * Not global recovery, transitive closure, internal resume or acceptance. */\n'
            'uint32_t uni_a029_0a2060_regs(UniExtraFpuRegs *fpu,const UniExtraFpuCalls *calls,\n'
            '                              const UniExtraMemory *memory)\n{\n'
            '    UniSec4Regs *regs=&fpu->integer;\n'
            '    if(!calls || !calls->invoke || !memory || !memory->read_fast || !memory->write ||\n'
            '       !memory->read_plain || !memory->write32_plain) abort();\n'
            '    if(calls->poll) calls->poll(calls->context,0x8c0a2060u,fpu);\n' + body)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--check', action='store_true', help='compare checked-in output without overwriting it')
    args = parser.parse_args()
    converted = transcribe(args.source.read_bytes())
    if args.check:
        if args.output.read_text() != converted:
            raise ValueError('maintained C differs from one-shot transcription; inspect, do not overwrite')
        print('Checked-in C matches the inspected one-shot transcription; no files changed.')
        return
    if args.output.exists():
        raise ValueError('output already exists; use --check or maintain the C directly')
    args.output.write_text(converted, encoding='utf-8', newline='\n')
    print('Entry-only C99 transcription written; source-hash/call/RTS/poll counts checked.')


if __name__ == '__main__':
    main()
