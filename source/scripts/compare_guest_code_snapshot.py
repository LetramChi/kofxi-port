#!/usr/bin/env python3
"""Check emitted instruction-word bytes against an original guest RAM snapshot.

Addresses come from translator comments, not an independent decoder. This
checks code identity at those addresses, not CPU semantics, execution coverage,
function boundaries or equality of the complete initial machine state.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated-dir', required=True, type=Path)
    parser.add_argument('--rom', required=True, type=Path)
    parser.add_argument('--snapshot', required=True, type=Path)
    parser.add_argument('--image-base', type=lambda v: int(v, 0), default=0x8C00FF00)
    parser.add_argument('--ram-base', type=lambda v: int(v, 0), default=0x8C000000)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    image, ram = args.rom.read_bytes(), args.snapshot.read_bytes()
    if len(ram) != 16 * 1024 * 1024 or not image:
        raise ValueError('Expected nonempty ROM and 16 MiB guest RAM snapshot')
    files = sorted(args.generated_dir.glob('kofxi_part_*.cpp'))
    if not files:
        raise ValueError('No generated translation units')
    pattern = re.compile(r'^\s*// (0x[0-9a-fA-F]{8}):\s*(.*)')
    addresses, excluded, fallback_words = set(), set(), set()
    for path in files:
        with path.open(encoding='utf-8') as source:
            for line in source:
                match = pattern.match(line)
                if not match:
                    continue
                address = int(match[1], 16)
                if args.image_base <= address and address + 2 <= args.image_base + len(image):
                    if address & 1:
                        raise ValueError(f'Unaligned instruction address: {address:#x}')
                    addresses.add(address)
                    if match[2].startswith('.word '):
                        fallback_words.add(address)
                else:
                    excluded.add(address)
    if not addresses:
        raise ValueError('No instruction-word addresses in ROM range')
    differences = []
    for address in sorted(addresses):
        source_offset, ram_offset = address - args.image_base, address - args.ram_base
        if not 0 <= ram_offset <= len(ram) - 2:
            raise ValueError(f'Address outside RAM snapshot: {address:#x}')
        expected, actual = image[source_offset:source_offset + 2], ram[ram_offset:ram_offset + 2]
        if expected != actual:
            differences.append(dict(address=f'0x{address:08x}', rom=expected.hex(), ram=actual.hex(),
                                    emitter_word_fallback=address in fallback_words))
    decoded_differences = [r for r in differences if not r['emitter_word_fallback']]
    result = dict(scope=__doc__.strip(), rom=str(args.rom), rom_sha256=digest(args.rom),
                  snapshot=str(args.snapshot), snapshot_sha256=digest(args.snapshot),
                  image_base=hex(args.image_base), ram_base=hex(args.ram_base),
                  generated_units_sha256={p.name: digest(p) for p in files},
                  instruction_word_addresses=len(addresses), compared_bytes=len(addresses) * 2,
                  excluded_addresses_outside_image=len(excluded),
                  different_words=len(differences), first_differences=differences[:16],
                  emitter_word_fallback_addresses=len(fallback_words),
                  decoded_instruction_addresses=len(addresses - fallback_words),
                  decoded_instruction_differences=len(decoded_differences),
                  decoded_instruction_words_equal=not decoded_differences,
                  equal=not differences)
    args.out.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({k: result[k] for k in ('instruction_word_addresses', 'compared_bytes',
                                            'different_words', 'first_differences', 'equal')}, indent=2))
    return 0 if result['equal'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
