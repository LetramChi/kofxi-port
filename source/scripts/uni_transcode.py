#!/usr/bin/env python3
"""Transcribe a generated SH-4 unit into a portable C body for decomp/kofxi/src/uni.c.

Why: the plan needs the remaining gameplay bodies recovered in C, and doing them by hand
does not scale. The generated unit already carries every semantic decision (frame offsets,
literal loads, resolved indirect call targets), so the transcription is mechanical: the
guest registers become a local array, guest memory goes through hal_mem_*, and guest calls
go through the UniSec4Calls bridge, which the differential verifier and the runtime
override machinery both provide.

Contract of an emitted body (matches the harness of recomp/tools/verify_uni_scene_transition
in --state-driver mode):

    uint32_t uni_<addr>(UniSec4Regs *regs, const UniSec4Calls *calls);

The body works on the caller's register file and hands the same pointer to the bridge, so a
guest call runs on the caller's own registers and stack exactly like an inline call - which is
what the original code relies on, since this codebase passes arguments in r0..r3 as often as in
r4..r7, and a pushed fifth argument is a plain store at r[15]. Guest memory goes through
hal_mem_*; cycles and interrupt delivery belong to the runtime adapter.

Refused (never silently mistranslated): CPU status-register writes, banked registers, FPU,
and any access the generator expressed through something other than the forms below.
"""

import argparse
import os
import re
import sys

GEN_DIRS = [
    os.path.join('build', 'recomp', 'games', 'kofxi', 'gen', 'kofxi.cpp'),
]
GEN_GLOB_DIR = os.path.join('build', 'recomp', 'games', 'kofxi', 'gen')

# Instructions whose generated statement touches state an emitted body cannot reproduce.
UNSUPPORTED = [
    (re.compile(r'\bc\.sr\b'), 'writes the CPU status register'),
    (re.compile(r'\bc\.r_bank\b'), 'uses banked registers'),
    (re.compile(r'\bc\.fpscr\b'), 'uses the FPU control register'),
    (re.compile(r'\bfr\[|\bc\.fr\b'), 'uses the FPU registers'),
    (re.compile(r'\bc\.vbr\b|c\.ssr\b|c\.spc\b|c\.sgr\b|c\.dbr\b|c\.fpul\b'),
     'uses a control register with no C counterpart'),
    (re.compile(r'\bm\.read\d+_at\(|\bm\.write\d+_fast\('),
     'uses an access form this transcriber does not model'),
    (re.compile(r'\b(rotcl|rotcr|negc|subv|addv|div0s|div1)\s*\('),
     'uses a shift/add-with-carry helper whose semantics are not ported'),
]


def read_sources(root):
    text = ''
    main = os.path.join(root, GEN_DIRS[0])
    if os.path.exists(main):
        with open(main, errors='ignore') as handle:
            text += handle.read()
    directory = os.path.join(root, GEN_GLOB_DIR)
    if os.path.isdir(directory):
        for name in sorted(os.listdir(directory)):
            if name.startswith('kofxi_part_') and name.endswith('.cpp'):
                with open(os.path.join(directory, name), errors='ignore') as handle:
                    text += handle.read()
    if not text:
        raise SystemExit('no generated sources under %s' % directory)
    return text


def extract_body(text, address):
    """Return the body lines of fn_<address>, without its trailing wrapper."""
    tag = '// fn_%x: guest ' % address
    start = text.find(tag)
    if start < 0:
        raise SystemExit('no generated body for 0x%X' % address)
    end = text.find('\nvoid fn_%x(Ctx& c, Memory& m)' % address, start)
    if end < 0:
        raise SystemExit('generated body for 0x%X has no wrapper' % address)
    lines = text[start:end].split('\n')
    while lines and not lines[-1].strip():
        lines.pop()
    # the last brace closes the generated resume function, not a block of the body
    if lines and lines[-1].strip() == '}':
        lines.pop()
    return lines


def drop_header(lines):
    """Drop the resume switch; the emitted body never resumes."""
    for index, line in enumerate(lines):
        if line.strip() == 'if (resume_pc) {':
            depth = 0
            for cursor in range(index, len(lines)):
                depth += lines[cursor].count('{') - lines[cursor].count('}')
                if depth == 0 and cursor > index:
                    return lines[cursor + 1:]
            raise SystemExit('unterminated resume switch')
    raise SystemExit('no resume switch in the body')


def expand_shifts(line):
    """SH-4 shift-by-register instructions are generated as calls to the runtime helpers.
    `uni_shad`/`uni_shld` in uni.c copy the authoritative semantics from
    engine/runtime/include/dream/runtime/sh4/ops.h: a non-negative count
    shifts LEFT, a negative count shifts right by 32 - (count & 31)."""
    for name in ('shad', 'shld'):
        line = re.sub(r'\b%s\s*\(' % name, 'uni_%s(' % name, line)
    return line


def strip_poll(line):
    """Hand an interrupt poll to the runtime, with the site pc the generated code sets
    (`if (c.cycles >= c.next_event) { c.pc = <site>; deliver_irq(c, m); }` becomes
    `if (calls->poll) calls->poll(calls->context, <site>, regs);`). The first attempt at this was
    measured worse because it delivered without the site pc; with the pc it is faithful, and the pc is
    mandatory - a poll that resumes at a stale pc corrupts the interrupt epilogue.
    wherever it appears. A branch can share the line with its poll
    (`if (!t) { if (c.cycles >= c.next_event) { deliver_irq(c, m); } goto L_x; }`), so the poll
    is cut out by matching braces instead of dropping the line - dropping it loses control
    flow, the same bug class as the cycle charge."""
    marker = 'if (c.cycles >= c.next_event) {'
    while True:
        start = line.find(marker)
        if start < 0:
            return line
        depth, cursor = 0, start + len(marker) - 1
        while cursor < len(line):
            if line[cursor] == '{':
                depth += 1
            elif line[cursor] == '}':
                depth -= 1
                if depth == 0:
                    break
            cursor += 1
        if cursor >= len(line):
            raise SystemExit('unterminated interrupt poll: ' + line.strip())
        span = line[start:cursor + 1]
        site = re.search(r'c\.pc = (?:resume_pc \? resume_pc : )?(0x[0-9a-f]+)u;', span)
        if site is None:
            raise SystemExit('poll without a site pc: ' + span)
        line = line[:start] + ('if (calls->poll) calls->poll(calls->context, %su, regs);' % site.group(1)) + line[cursor + 1:]


def accumulate_charge(line):
    """Turn a cycle charge into an accumulation on the register file instead of dropping it.

    A branch and its charge can share a line (`if (!c.t) { c.cycles += 1; goto L_x; }`), so
    dropping whole lines would drop control flow - a bug the differential caught. The charges are
    also the only cycle accounting the translated unit does (the interpreter's per-instruction
    count does not apply to translated code), so the body reports them and the runtime override,
    as well as this harness, compares them against the native run."""
    line = re.sub(r'c\.cycles \+= ([^;]+);', r'regs->cycles += \1;', line)
    line = re.sub(r'regs->cycles \+= static_cast<std::uint32_t>\((-?\d+)\);', r'regs->cycles += (uint32_t)(\1);', line)
    return line


def cast_transforms(line):
    line = re.sub(r'static_cast<std::uint(\d+)_t>', r'(uint\1_t)', line)
    line = re.sub(r'static_cast<std::int(\d+)_t>', r'(int\1_t)', line)
    line = re.sub(r'std::uint(\d+)_t', r'uint\1_t', line)
    line = re.sub(r'std::int(\d+)_t', r'int\1_t', line)
    line = re.sub(r'\bc\.r\[(\d+)\]', r'regs->r[\1]', line)
    line = line.replace('c.macl', 'regs->macl').replace('c.mach', 'regs->mach')
    line = re.sub(r'\bc\.t\b', 'regs->t', line)
    line = re.sub(r'\bc\.pr\b', 'regs->pr', line)
    line = re.sub(r'm\.read(\d+)_fast\(', r'hal_mem_read\1(', line)
    line = re.sub(r'm\.write(\d+)_at\(0x[0-9a-f]+u, ', r'hal_mem_write\1(', line)
    line = re.sub(r'c\.pc = 0x[0-9a-f]+u; ?', '', line)
    return line


def pushed_stack_word(recent):
    """The fifth guest argument is the word at r[15], which is what the original callee
    reads at its entry stack pointer. Reading it is untraced (it is below sp) and it is
    what the native side sees, whether the original pushed a word there or left it stale."""
    return True


def call_block(target, indirect, recent):
    """Emit the bridge dispatch for one guest call. The callee runs on the caller's own register
    file, so argument registers outside the standard four and the pushed fifth argument at r[15]
    behave exactly like an inline call."""
    target_text = target if indirect else '0x%su' % target
    return [
        '{',
        '    regs->r[0] = calls->invoke_regs(calls->context, %s, regs);' % target_text,
        '}',
    ]


def transcribe(address, lines):
    lines = drop_header(lines)
    out = []
    recent = []
    index = 0
    while index < len(lines):
        line = lines[index]
        index += 1
        stripped = line.strip()
        for pattern, why in UNSUPPORTED:
            if pattern.search(line):
                raise SystemExit('0x%X %s: %s' % (address, why, stripped))
        if re.search(r'// 0x[0-9a-f]+: rts\b', line):
            # A body can hold several returns (the generator emits one epilogue per rts). Emit
            # the rts cycle charge, then the C return, and skip that epilogue block - the blocks
            # after it can still be jump targets, so breaking out would leave labels undefined.
            indent = line[:len(line) - len(line.lstrip())]
            charge = re.search(r'c\.cycles \+= (\d+);', lines[index] if index < len(lines) else '')
            if charge:
                out.append('%sregs->cycles += %su;' % (indent, charge.group(1)))
            out.append('%sregs->pc = regs->pr;' % indent)
            out.append('%sreturn regs->r[0];' % indent)
            depth = 0
            opened = False
            while index < len(lines):
                current = lines[index]
                index += 1
                depth += current.count('{') - current.count('}')
                if current.count('{'):
                    opened = True
                if opened and depth <= 0:
                    break
            recent = []
            continue
        match = re.search(r'call_guest_direct\(c, m, (0x[0-9a-f]+)u, &[A-Za-z_][A-Za-z0-9_]*\);', line)
        if match:
            indent = line[:len(line) - len(line.lstrip())]
            for block_line in call_block(match.group(1)[2:], False, recent):
                out.append(indent + block_line)
            recent = []
            continue
        match = re.search(r'call_guest_indirect\(c, m, ([^)]+)\);', line)
        if match:
            indent = line[:len(line) - len(line.lstrip())]
            for block_line in call_block(match.group(1), True, recent):
                out.append(indent + block_line)
            recent = []
            continue
        cleaned = accumulate_charge(strip_poll(line))
        if 'deliver_irq(c, m);' in cleaned:
            raise SystemExit('0x%X unmodelled interrupt poll: %s' % (address, stripped))
        cleaned = re.sub(r'c\.pc = 0x[0-9a-f]+u; ?', '', cleaned)
        transformed = expand_shifts(cast_transforms(cleaned))
        if transformed.strip() == '' or transformed.strip().startswith('/* nop'):
            continue
        out.append(transformed)
        if re.search(r'\b(if|goto)\b', transformed) or transformed.strip().endswith(':'):
            recent = []
        else:
            recent.append(transformed)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('address', help='guest address of the body, e.g. 0x8C06E3A8')
    parser.add_argument('--root', default='.')
    parser.add_argument('--out', help='write the body here instead of stdout')
    parser.add_argument('--name', help='override the emitted function name')
    arguments = parser.parse_args()

    address = int(arguments.address, 16)
    text = read_sources(arguments.root)
    lines = extract_body(text, address)
    body = transcribe(address, lines)
    depth = 0
    for line in body:
        depth += line.count('{') - line.count('}')
    if depth != 0:
        raise SystemExit('unbalanced braces (%d) in the transcription' % depth)

    name = arguments.name or 'uni_%x' % address
    header = [
        '/* 0x%X: transcribed from the generated unit by scripts/uni_transcode.py.' % address,
        ' * The body works on the caller\'s register file and hands the same pointer to the bridge, so',
        ' * every guest call runs on the caller\'s registers and stack exactly like an inline call.',
        ' * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter\'s business. */',
        'uint32_t %s(UniSec4Regs *regs, const UniSec4Calls *calls)' % name,
        '{',
    ]
    text_out = '\n'.join(header + body + ['}', ''])
    if arguments.out:
        with open(arguments.out, 'w') as handle:
            handle.write(text_out)
        print('wrote %s (%d lines)' % (arguments.out, len(body)))
    else:
        sys.stdout.write(text_out)


if __name__ == '__main__':
    main()
