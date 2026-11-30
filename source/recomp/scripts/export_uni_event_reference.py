"""Unmodified dispatcher reference, real-instruction callee wrappers and prior fixtures."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from export_uni_extra_e_reference import extract


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('fixtures', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--holly-fixtures', type=Path)
    parser.add_argument('--fpu-fixtures', type=Path)
    args = parser.parse_args()
    raw = args.source.read_bytes()
    body = extract(raw.decode().replace('\r\n', '\n'), '8c0a2060')
    callees = sorted(set(re.findall(r'call_guest_direct\(c, m, (0x[0-9a-f]+)u, &(\w+)\)', body)))
    if len(callees) != 38:
        raise ValueError('changed callee set requires review')
    evidence_raw = args.fixtures.read_bytes()
    if hashlib.sha256(evidence_raw).hexdigest() != '148ac4031d7f06e7dfcfd4fcb06dde4727154ce5629f5797dc67e87f8f874865':
        raise ValueError('fixture evidence changed: review before selecting cases')
    evidence = json.loads(evidence_raw)
    probes = evidence['system_g2']['probes']
    clean = [p for p in probes if p['outcome'] in ('success', 'reject')]
    if len(clean) != 155 or sum(p['outcome'] == 'success' for p in clean) != 71:
        raise ValueError('fixture coverage changed')
    lines = ['// Unchanged emitted reference; source SHA-256: ' + hashlib.sha256(raw).hexdigest(),
             'using dream::sh4::Ctx; using dream::Memory;']
    lines += [f'static void {symbol}(Ctx&,Memory&);' for _, symbol in callees]
    # Transitive reference: the emitted queue body calls the emitted dispatcher
    # directly, so an emitted-vs-C comparison covers both bodies at once.
    queue_text = raw.decode().replace('\r\n', '\n')
    queue_body = extract(queue_text, '8c08258c')
    queue_callees = sorted(set(re.findall(r'call_guest_direct\(c, m, (0x[0-9a-f]+)u, &(\w+)\)', queue_body)))
    if queue_callees != [('0x8c0a2060', 'fn_8c0a2060')]:
        raise ValueError('queue reference must call the dispatcher and nothing else')
    if len(re.findall(r'// (0x[0-9a-f]+): rts', queue_body)) != 1:
        raise ValueError('changed queue RTS sites require review')
    lines += ['namespace event_original { using namespace dream::sh4;', body, queue_body, '}']
    lines += [f'static void {symbol}(Ctx& c,Memory& m) {{ event_original_call(c,m,{address}u); }}'
              for address, symbol in callees]
    lines += ['static constexpr EventFixture event_fixtures[]{']
    lines += ['    {' + p['descriptor'] + 'u,' + p['r0'] + 'u,' + p['pc'] + 'u},' for p in clean]
    lines += ['};']
    if args.holly_fixtures:
        holly_raw = args.holly_fixtures.read_bytes()
        if hashlib.sha256(holly_raw).hexdigest() != '6c7aa3380e9e7ac0bd8ceb7446a2c265abe3239187f54af94f6056bd86bb7d84':
            raise ValueError('Holly fixture evidence changed: review before selecting cases')
        holly = json.loads(holly_raw)['system_holly_full']['probes']
        if len(holly) != 256 or any(p['outcome'] not in ('success', 'reject') for p in holly):
            raise ValueError('Holly fixture scan is not complete/clean')
        lines += ['static constexpr EventFixture event_holly_fixtures[]{']
        lines += ['    {' + p['descriptor'] + 'u,' + p['r0'] + 'u,' + p['pc'] + 'u},' for p in holly]
        lines += ['};']
    if args.fpu_fixtures:
        fpu_raw = args.fpu_fixtures.read_bytes()
        if hashlib.sha256(fpu_raw).hexdigest() != 'e7a6674c2e23fc4f02c60bf1bf3f8ce22aa2aa152825a962a8f98afd7c7e4f1c':
            raise ValueError('FPU evidence changed: review before selecting cases')
        profiles = json.loads(fpu_raw)['profiles']
        lines += ['static constexpr EventFixture event_fpu_fixtures[]{']
        for mode in (0, 0x80000, 0x100000, 0x180000):
            probes = profiles[str(mode)]['probes']
            if len(probes) != 15 or any(p['outcome'] not in ('success', 'reject') for p in probes):
                raise ValueError('incomplete FPU fixtures')
            lines += ['    {' + p['descriptor'] + 'u,' + p['r0'] + 'u,' + p['pc'] + 'u,' + str(mode) + 'u},' for p in probes]
        lines += ['};']
    rts = re.findall(r'// (0x[0-9a-f]+): rts', body)
    if len(rts) != 26:
        raise ValueError('changed RTS sites require review')
    lines += ['static constexpr std::uint32_t event_rts[]{' + ','.join(a + 'u' for a in rts) + '};']
    # IRQ/nonlocal tests need actual emitted function boundaries. A raw
    # interpreter run waiting for the old PR would otherwise execute a switched
    # PR as code instead of propagating the emitted callee's NonLocalReturn.
    irq_addresses = ('8c0a0a84', '8c0bc688', '8c0a14a0')
    lines += ['namespace event_irq_original { using namespace dream::sh4;']
    lines += [extract(raw.decode().replace('\r\n', '\n'), a) for a in irq_addresses]
    lines += ['}', 'static void register_event_irq_originals() {',
              '    static const dream::sh4::FunctionEntry entries[]{']
    lines += [f'        {{0x{a}u,&event_irq_original::fn_{a}}},' for a in irq_addresses]
    lines += ['    }; dream::sh4::register_functions(entries,3);', '}']
    args.output.write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
