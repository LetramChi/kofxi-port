#!/usr/bin/env python3
"""Check that IRQ baseline fixtures retain the original emitted function bodies."""
import argparse
import hashlib
from pathlib import Path


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source', type=Path, default=Path('build/recomp-win-window/games/kofxi/gen/kofxi_part_07.cpp'))
    p.add_argument('--fixture', type=Path, default=Path('recomp/tools/fixtures/uni_relative_original.inc'))
    p.add_argument('--address', action='append', help='Original entry hex without 0x; repeat for each fixture body')
    args = p.parse_args()
    raw = args.source.read_bytes()
    source, fixture = args.source.read_text(), args.fixture.read_text()
    if '// Source SHA256: ' + hashlib.sha256(raw).hexdigest() not in fixture:
        raise ValueError('Generated source identity does not match fixture provenance')
    for address in args.address or ['8c0840fa', '8c083c20']:
        signature = f'static void fn_{address}__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {{'
        start = source.index(signature)
        end = source.index(f'void fn_{address}(Ctx& c, Memory& m)', start)
        end = source.index('\n', end)
        original = source[start:end]
        if fixture.count(original) != 1:
            raise ValueError('Original emitted body changed or missing at ' + address)
    print('PASS: both emitted function bodies preserved exactly; source SHA256 matches')


if __name__ == '__main__':
    main()
