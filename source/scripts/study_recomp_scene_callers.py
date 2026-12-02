#!/usr/bin/env python3
"""Inventory direct scene-transition requests and raw ROM pointer occurrences."""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated', type=Path, default=Path('build/recomp/games/kofxi/gen'))
    parser.add_argument('--payload', type=Path, default=Path('decrypted/ax3201p01.fmem1.dec'))
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    payload = args.payload.read_bytes()
    callers, sources = [], {}
    for path in sorted(args.generated.glob('kofxi_part_*.cpp')):
        raw = path.read_bytes()
        lines = raw.decode().splitlines()
        function, start = None, 0
        for index, line in enumerate(lines):
            match = re.match(r'// fn_(8c[0-9a-f]+): guest', line)
            if match:
                function, start = int(match[1], 16), index
            if 'call_guest_direct(c, m, 0x8c0950ccu,' not in line:
                continue
            call_pc = int(re.search(r'c.pc = (0x[0-9a-f]+)u', line)[1], 16)
            prefix = lines[max(start, index - 16):index]
            assignments = [row for row in prefix if 'c.r[4] =' in row]
            if not assignments:
                raise ValueError(f'Unresolved argument at {call_pc:08x}')
            literal = re.fullmatch(r'\s*c.r\[4\] = static_cast<std::uint32_t>\((\d+)\);', assignments[-1])
            if not literal:
                raise ValueError(f'Nonliteral argument at {call_pc:08x}')
            # Current corpus has a nop delay slot and no intervening register writes.
            if '/* nop */' not in prefix[-2:]:
                # whitespace is significant in generated source; inspect stripped lines.
                if '/* nop */' not in [row.strip() for row in prefix[-2:]]:
                    raise ValueError('Unresolved delay slot')
            pointers = []
            needle = struct.pack('<I', function)
            offset = 0
            while (offset := payload.find(needle, offset)) >= 0:
                pointers.append(f'0x{0x8C00FF00 + offset:08X}')
                offset += 1
            callers.append({'function': f'0x{function:08X}', 'call_pc': f'0x{call_pc:08X}',
                            'requested_word': int(literal[1]),
                            'source': str(path), 'line': index + 1,
                            'function_pointer_occurrences_in_payload': pointers})
            sources[str(path)] = hashlib.sha256(raw).hexdigest()
    if not callers:
        raise ValueError('No callsites found')
    result = {'target': '0x8C0950CC', 'payload_load_address': '0x8C00FF00',
              'callsites': callers, 'sha256': {str(args.payload): hashlib.sha256(payload).hexdigest(), **sources},
              'limits': ['Static generated direct calls only; indirect calls may be absent',
                         'Pointer byte occurrences do not prove table type or runtime invocation',
                         'Literal request does not identify winner/progression policy',
                         'No causal attribution to recorded frames']}
    args.out.write_text(json.dumps(result, indent=2) + '\n')
    print(f'{len(callers)} direct request callsites; {sum(c["requested_word"] == 0x308 for c in callers)} request 0308')


if __name__ == '__main__':
    main()
