"""Static Sec1→Sec3→Sec2 routes; no assertion of gameplay semantics."""
import struct

def selected_rows(data1, data2, data3):
    """Apply D114's Sec1 type branch, preserving unresolved references."""
    if len(data1) < 10 or len(data3) < 10 or len(data2) != 256:
        return []
    start = struct.unpack_from('<H', data1, 8)[0]
    table_end = struct.unpack_from('<H', data1)[0]
    if table_end < 10 or table_end % 2 or table_end > len(data1):
        raise ValueError('Invalid Sec1 offset table')
    if start == 65535:
        return []
    if not table_end <= start <= len(data1) - 2:
        raise ValueError('Invalid Sec1 subtable 4 offset')
    offsets = struct.unpack_from(f'<{table_end // 2}H', data1)
    end = min([x for x in offsets if start < x <= len(data1)] + [len(data1)])
    count = struct.unpack_from('<H', data1, start)[0]
    if start + 2 + count * 22 > end:
        raise ValueError('Sec1 subtable 4 count exceeds section')
    candidates = {r['candidate_record']: r for r in candidate_rows(data2, data3)}
    rows = []
    for index in range(count):
        pos = start + 2 + index * 22
        selector, _, flags = struct.unpack_from('<3H', data1, pos)
        kind = flags & 3
        if kind not in (1, 3):
            continue
        record = selector & 255
        ref = candidates.get(record)
        rows.append({'sec1_record': index, 'type': kind, 'sec3_record': record,
                     'status': 'missing_sec3_record' if ref is None else
                     ('within_block1' if ref['within_block1'] else 'outside_block1'),
                     'reference': ref})
    return rows
def candidate_rows(data2, data3):
    """Sec3 subtable 4, six-byte candidate records; caller selects Sec2 block 1."""
    if len(data2) != 256 or struct.unpack_from('<4H', data2) != (8, 104, 200, 216):
        return []
    if len(data3) < 10:
        return []
    table_end = struct.unpack_from('<H', data3)[0]
    if table_end < 10 or table_end % 2 or table_end > len(data3):
        return []
    offsets = struct.unpack_from(f'<{table_end // 2}H', data3)
    start = offsets[4]
    if start == 65535 or not table_end <= start < len(data3):
        return []
    end = min([x for x in offsets if start < x <= len(data3)] + [len(data3)])
    rows = []
    for pos in range(start, end - 5, 6):
        high = data3[pos + 1]
        index = (high + 255) & 255
        valid = index < 16
        rows.append({'sec3_offset': pos, 'candidate_record': (pos-start)//6,
                     'high_byte': high, 'sec2_index': index,
                     'within_block1': valid,
                     'sec2_word1_s16': struct.unpack_from('<h', data2, 104 + 6*index + 2)[0] if valid else None})
    return rows
