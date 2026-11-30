#!/usr/bin/env python3
"""Resolve Windows RIP samples with their matching MSVC linker map (no PDB/network).

These are wall-clock instruction-pointer samples, not exclusive CPU times.
Inlining is attributed to the enclosing linker symbol. Folded aliases remain
visible; nearest-symbol resolution does not prove a function's exact boundary.
"""
import argparse
from bisect import bisect_right
from collections import Counter, defaultdict
import csv
import ctypes
import hashlib
import json
import os
from pathlib import Path, PureWindowsPath
import re


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def load_map(path):
    text = path.read_text(encoding='utf-8', errors='replace')
    base = re.search(r'Preferred load address is ([0-9a-fA-F]+)', text)
    if not base:
        raise ValueError('Not an MSVC linker map: preferred base missing')
    base = int(base[1], 16)
    sections = defaultdict(list)
    for match in re.finditer(r'^\s*([0-9a-fA-F]{4}):([0-9a-fA-F]+)\s+([0-9a-fA-F]+)H\s+\S+\s+CODE\s*$', text, re.M):
        sections[int(match[1], 16)].append((int(match[2], 16), int(match[3], 16)))
    symbols = defaultdict(list)
    seen = set()
    section_bases = {}
    for line in text.splitlines():
        match = re.match(r'^\s*([0-9a-fA-F]{4}):([0-9a-fA-F]+)\s+(\S+)\s+([0-9a-fA-F]{16})\s+(.*)$', line)
        if not match or int(match[1], 16) not in sections:
            continue
        section, offset, name, absolute, tail = match.groups()
        # Static $LN labels are internal jump-table/exception labels, not function boundaries.
        if not re.match(r'^f(?:\s|$)', tail.strip()):
            continue
        section, offset, rva = int(section, 16), int(offset, 16), int(absolute, 16) - base
        section_bases[section] = rva - offset
        obj = re.sub(r'^(?:[fi]\s+)+', '', tail.strip())
        record = {'symbol': name, 'object': obj}
        identity = (rva, name, obj)
        if identity not in seen:
            seen.add(identity)
            symbols[rva].append(record)
    ranges = [(section_bases[s] + offset, section_bases[s] + offset + size)
              for s, values in sections.items() if s in section_bases for offset, size in values]
    if not symbols or not ranges:
        raise ValueError('No code symbols/ranges in linker map')
    return sorted(symbols), symbols, ranges


def demangle(symbol):
    if os.name != 'nt' or not symbol.startswith('?'):
        return symbol
    buffer = ctypes.create_string_buffer(8192)
    api = ctypes.WinDLL('dbghelp').UnDecorateSymbolName
    api.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_uint32]
    api.restype = ctypes.c_uint32
    return buffer.value.decode('utf-8', errors='replace') if api(symbol.encode(), buffer, len(buffer), 0) else symbol


def category(aliases):
    names = ' '.join(item['symbol'] for item in aliases)
    objects = ' '.join(item['object'] for item in aliases).lower()
    if 'dc_memory.cpp.obj' in objects or '@DcMemory@mem@dream' in names or re.search(r'\?(?:read|write)\d+(?:_fast|_at)?@Memory@dream', names):
        return 'memory_out_of_line'
    for obj, label in [('abi_bare.cpp.obj', 'guest_dispatch_abi'), ('arm7.cpp.obj', 'arm7'),
                       ('mixer.cpp.obj', 'mixer_dsp'), ('aica.cpp.obj', 'aica_other'),
                       ('scheduler.cpp.obj', 'scheduler'), ('system.cpp.obj', 'system_irq'),
                       ('versus.cpp.obj', 'capture'), ('uni_probe.cpp.obj', 'uni_probe')]:
        if obj in objects:
            return label
    if re.search(r'kofxi_(?:part_\d+|reloc_\w+)\.cpp\.obj', objects):
        return 'translated_code_including_inlined_helpers'
    return 'other_main_image'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('session', type=Path)
    parser.add_argument('--first-frame', type=int, default=0)
    parser.add_argument('--last-frame', type=int)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    meta = json.loads((args.session / 'session.json').read_text(encoding='utf-8'))
    identity = meta.get('host_samples')
    if not identity or not identity.get('samples_captured'):
        raise ValueError('Session has no completed host sample capture')
    sample_file, map_file = args.session / identity['file'], args.session / 'host-image.map'
    if digest(sample_file) != identity['sha256'] or digest(map_file) != identity['map_sha256']:
        raise ValueError('Sample or map identity differs from session metadata')
    addresses, symbols, ranges = load_map(map_file)
    image = PureWindowsPath(meta['binary']).name.lower()
    modules, categories, hits = Counter(), Counter(), Counter()
    blocks = defaultdict(Counter)
    symbol_categories = {rva: category(aliases) for rva, aliases in symbols.items()}
    total, read = 0, 0
    with sample_file.open(encoding='utf-8', newline='') as stream:
        for row in csv.DictReader(stream):
            read += 1
            frame = int(row['frame'])
            if frame < args.first_frame or (args.last_frame is not None and frame > args.last_frame):
                continue
            total += 1
            module = PureWindowsPath(row['module']).name.lower() or '<unresolved>'
            modules[module] += 1
            rip, module_base = int(row['rip'], 16), int(row['module_base'], 16)
            rva = rip - module_base
            label = 'external:' + module
            if module == image:
                index = bisect_right(addresses, rva) - 1
                if index >= 0 and any(start <= rva < end for start, end in ranges):
                    symbol_rva = addresses[index]
                    label = symbol_categories[symbol_rva]
                    hits[symbol_rva] += 1
                else:
                    label = 'unresolved_main_image'
            categories[label] += 1
            blocks[(frame // 1000) * 1000][label] += 1
    if read != identity['samples_captured'] or not total:
        raise ValueError('Truncated sample CSV or empty selected frame range')
    def counts(counter):
        return [{'name': name, 'samples': count, 'percent': round(100 * count / sum(counter.values()), 3)}
                for name, count in counter.most_common()]
    result = {
        'scope': 'Wall-clock instruction-pointer samples; no stack walk. Inlined work stays with enclosing linker symbol; nearest symbol and folded aliases are not exact call boundaries or exclusive CPU time.',
        'binary_sha256': meta['binary_sha256'], 'map_sha256': identity['map_sha256'],
        'samples_sha256': identity['sha256'], 'samples_total': read, 'samples_selected': total,
        'first_frame': args.first_frame, 'last_frame': args.last_frame,
        'modules': counts(modules), 'categories': counts(categories),
        'frame_blocks': {str(frame): counts(values) for frame, values in sorted(blocks.items())},
        'top_main_symbols': [dict(rva=hex(rva), samples=count, percent=round(100 * count / total, 3),
            aliases=[dict(item, readable=demangle(item['symbol'])) for item in symbols[rva]])
            for rva, count in hits.most_common(50)],
    }
    args.out.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({'samples': total, 'modules': result['modules'], 'categories': result['categories']}, indent=2))


if __name__ == '__main__':
    main()
