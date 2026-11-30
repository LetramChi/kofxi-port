#!/usr/bin/env python3
"""Static evidence for the object registry used by Sec2 consumers.

Models address arithmetic only; does not emulate initialization or prove runtime
reachability. This registry is distinct from the interrupt-handler registry.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from trace_sec2_indirect import BASE, SIZE

ROW_BASE = 0x8C27CBF8
SLOT_BASE = 0x8C27CC0C
STRIDE = 0x1F8


def descriptor(group, slot, mode):
    if group not in range(4) or slot not in range(4) or mode not in (0x100, 0x200):
        raise ValueError('Expected two-bit group/slot and observed mode 0x100/0x200')
    return (group << 2) | (slot << 4) | group | mode


def slot_address(value):
    return SLOT_BASE + STRIDE * ((value & 0x0C) >> 2) + 4 * ((value & 0x30) >> 4)


def compare_objects(memory, group, value):
    """Synthetic memory model of the two getters, with explicit missing data."""
    active_record = memory[ROW_BASE + STRIDE * group]
    slot_record = memory[slot_address(value)]
    return memory[active_record + 16], memory[slot_record + 16]


WINDOWS = {
    'slot_creation': (0x8C0CAA6E, 0x8C0CAAB6),
    'initial_selection_copy': (0x8C0CAB2E, 0x8C0CABBC),
    'descriptor_construction': (0x8C0CABC4, 0x8C0CAC1E),
    'first_object_descriptor_store': (0x8C0CAC3E, 0x8C0CAC78),
    'selected_slot_initializer': (0x8C0CACB4, 0x8C0CAD0A),
    'descriptor_initializer': (0x8C07961E, 0x8C079698),
    'selection_update_source': (0x8C075334, 0x8C075418),
    'selection_update_store': (0x8C075750, 0x8C0757D4),
    'registry_getters': (0x8C0A377A, 0x8C0A3892),
}
POOLS = {
    0x8C0CAB10: 4, 0x8C0CABB0: 4, 0x8C0CABB4: 4, 0x8C0CABB8: 4,
    0x8C0CABF8: 2, 0x8C0CABFA: 2, 0x8C0CACC6: 2, 0x8C0CACCA: 2,
    0x8C0CACE0: 4, 0x8C0CACE4: 4, 0x8C0CADC4: 4,
    0x8C07967E: 2, 0x8C075410: 4, 0x8C0757C8: 4, 0x8C0757CC: 4,
    0x8C0A37B0: 2, 0x8C0A37B4: 4, 0x8C0A37F8: 2, 0x8C0A37FC: 4,
}


def literal_loads(code, base, values):
    """PC-relative long-load candidates; not proven memory accesses."""
    rows = []
    for pos in range(0, len(code) - 1, 2):
        word = struct.unpack_from('<H', code, pos)[0]
        if word >> 12 != 13:
            continue
        pool = ((base + pos + 4) & ~3) + (word & 255) * 4
        offset = pool - base
        if 0 <= offset <= len(code) - 4:
            value = struct.unpack_from('<I', code, offset)[0]
            if value in values:
                rows.append({'load': hex(base + pos), 'pool': hex(pool),
                             'value': hex(value), 'register': (word >> 8) & 15})
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('--json', required=True, type=Path)
    args = parser.parse_args()
    raw = args.image.read_bytes()
    if len(raw) < 256 + SIZE:
        parser.error('truncated code image')
    code = raw[256:256 + SIZE]
    result = {
        'image_sha256': hashlib.sha256(raw).hexdigest(),
        'literal_candidates': literal_loads(code, BASE, {ROW_BASE, SLOT_BASE}),
        'pools': {hex(addr): hex(int.from_bytes(code[addr-BASE:addr-BASE+n], 'little'))
                  for addr, n in POOLS.items()},
        'windows': {name: {'start': hex(start), 'end_exclusive': hex(end),
                           'hex': code[start-BASE:end-BASE].hex()}
                    for name, (start, end) in WINDOWS.items()},
        'address_model': [{'group': g, 'slot': s, 'mode': hex(m),
                           'descriptor': hex(descriptor(g, s, m)),
                           'row_address': hex(ROW_BASE + STRIDE * g),
                           'slot_address': hex(slot_address(descriptor(g, s, m)))}
                          for g in range(2) for s in range(3) for m in (0x100, 0x200)],
        'limit': 'Address-model rows are synthetic, not observations of allocated slots. Alias depends on the selected pointer and descriptor remaining consistent.'}
    args.json.write_text(json.dumps(result, indent=2) + '\n')
    print(f"{len(result['literal_candidates'])} load candidates; {len(WINDOWS)} evidence windows")


if __name__ == '__main__':
    main()
