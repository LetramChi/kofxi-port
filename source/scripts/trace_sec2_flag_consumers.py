#!/usr/bin/env python3
"""Reproducible static evidence for Sec2's downstream flag consumers.

Linear scans include data and unreachable code. Windows are manually selected;
this is not a control-flow or object-alias proof.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from trace_sec2_indirect import BASE, SIZE, adjacent_calls, word_literal_loads


def direct_calls(code, base, targets):
    rows = []
    for pos in range(0, len(code) - 1, 2):
        word = struct.unpack_from('<H', code, pos)[0]
        if word >> 12 != 0xB:
            continue
        disp = word & 0xFFF
        if disp & 0x800:
            disp -= 0x1000
        target = base + pos + 4 + 2 * disp
        if target in targets:
            rows.append({'call': hex(base + pos), 'target': hex(target)})
    return rows


def classify_byte(value, thresholds):
    """E4DF4 first inclusive upper bound; E4E4A relative index.

    Model only the observed complete, strictly increasing byte partition.
    Reject other tables rather than infer behavior outside that layout.
    """
    if (len(thresholds) != 20 or thresholds[-1] != 255
            or thresholds[0] < 0
            or any(a >= b for a, b in zip(thresholds, thresholds[1:]))):
        raise ValueError('Expected 20 increasing byte bounds ending at 255')
    if not 0 <= value <= 255:
        raise ValueError('Expected unsigned byte')
    index = next(i for i, upper in enumerate(thresholds) if value <= upper)
    lower = 0 if index == 0 else thresholds[index - 1] + 1
    return index, value - lower


def dispatch_evidence(code, base):
    def words(address, count, signed=False):
        offset = address - base
        if offset < 0 or offset + count * 4 > len(code):
            raise ValueError('Dispatch evidence outside image')
        return struct.unpack_from('<' + ('i' if signed else 'I') * count, code, offset)

    threshold_base = words(0x8C0E4E20, 1)[0]
    first_table = words(0x8C0E46C0, 1)[0]
    second_table = words(0x8C0E470C, 1)[0]
    thresholds = words(threshold_base, 20, signed=True)
    first = words(first_table, 20)
    second = words(second_table, 20)
    rows = []
    for value in range(256):
        index, relative = classify_byte(value, thresholds)
        rows.append({'byte': value, 'index': index, 'relative': relative,
                     'first_handler': hex(first[index]),
                     'second_handler': hex(second[index])})
    return {'threshold_base': hex(threshold_base), 'thresholds': thresholds,
            'first_table': hex(first_table), 'second_table': hex(second_table),
            'byte_routes': rows}


WINDOWS = {
    'action_object_origin': (0x8C06E3A8, 0x8C06E42C),
    'comparison_object_argument': (0x8C0E6290, 0x8C0E62B8),
    'comparison_and_flag_write': (0x8C0E6330, 0x8C0E6430),
    'wrapper_object_argument': (0x8C0E806C, 0x8C0E8076),
    'wrapper_selector2': (0x8C0E814C, 0x8C0E81DC),
    'neighbor_gate_and_writes': (0x8C0E8244, 0x8C0E82D0),
    'caller_object_argument': (0x8C0E82D0, 0x8C0E82E0),
    'direct_wrapper_callers': (0x8C0E8460, 0x8C0E84D0),
    'second_reader_argument': (0x8C0E8962, 0x8C0E8982),
    'second_reader': (0x8C0E8A72, 0x8C0E8AD4),
    'function_table': (0x8C131D38, 0x8C131D64),
    'table_dispatch_a': (0x8C0E4660, 0x8C0E46C4),
    'table_dispatch_b': (0x8C0E7220, 0x8C0E7254),
    'common_caller_prologue': (0x8C0E24E4, 0x8C0E251C),
    'common_caller_dispatch': (0x8C0E27AC, 0x8C0E2888),
    'second_table_dispatch': (0x8C0E46C4, 0x8C0E4710),
    'byte_classifier': (0x8C0E4DF4, 0x8C0E4E98),
    'replay_object_argument': (0x8C0E71B0, 0x8C0E7220),
    'outer_object_lookup': (0x8C0744E0, 0x8C0745C0),
    'registry_getters': (0x8C0A377A, 0x8C0A3892),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('--json', type=Path, required=True)
    args = parser.parse_args()
    raw = args.image.read_bytes()
    if len(raw) < 256 + SIZE:
        parser.error('truncated code image')
    code = raw[256:256 + SIZE]
    offsets = word_literal_loads(code, BASE, 0x238)
    bits = word_literal_loads(code, BASE, 0x4000)
    targets = (0x8C0E6290, 0x8C0E806C, 0x8C0E82D0,
               0x8C0E4660, 0x8C0E46C4, 0x8C0E71B0, 0x8C0E24E4)
    result = {
        'image_sha256': hashlib.sha256(raw).hexdigest(),
        'code_base': hex(BASE), 'code_size': SIZE,
        'dispatch': dispatch_evidence(code, BASE),
        'nearby_load_candidates': [
            {'bit_load': b, 'offset_loads': neighbors}
            for b in bits
            if (neighbors := [a for a in offsets if abs(int(a['load'], 16) - int(b['load'], 16)) < 40])],
        'adjacent_calls': adjacent_calls(code, BASE, targets),
        'direct_calls': direct_calls(code, BASE, targets),
        'target_literals': {hex(t): [hex(BASE + p) for p in range(0, len(code)-3, 2)
                                   if code[p:p+4] == struct.pack('<I', t)] for t in targets},
        'windows': {name: {'start': hex(start), 'end_exclusive': hex(end),
                           'hex': code[start-BASE:end-BASE].hex()}
                    for name, (start, end) in WINDOWS.items()},
        'limit': 'Linear candidates and manually inspected windows, not exhaustive consumers or proven object identity.'}
    args.json.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps({k: result[k] for k in ('nearby_load_candidates', 'direct_calls', 'adjacent_calls', 'target_literals')}, indent=2))


if __name__ == '__main__':
    main()
