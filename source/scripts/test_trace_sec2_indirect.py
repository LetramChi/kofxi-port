import struct
import unittest
from trace_sec2_indirect import (KNOWN_VARIANT_BOUNDARY, adjacent_calls,
                                 candidate_rows, selected_rows, word_literal_loads)


class TraceTests(unittest.TestCase):
    def test_known_consumer_does_not_select_extended_tail(self):
        self.assertEqual(KNOWN_VARIANT_BOUNDARY['selected_block_index'], 1)
        self.assertEqual(KNOWN_VARIANT_BOUNDARY['tail_entry_index'], 3)
        self.assertNotEqual(KNOWN_VARIANT_BOUNDARY['selected_block_index'],
                            KNOWN_VARIANT_BOUNDARY['tail_entry_index'])

    def test_word_pc_relative_does_not_align_like_long_load(self):
        code = struct.pack('<4H', 0x0009, 0x9300, 0x0009, 0x024C)
        self.assertEqual(word_literal_loads(code, 0x1000, 0x24C),
                         [{'load': '0x1002', 'pool': '0x1006', 'register': 3}])
        self.assertEqual(word_literal_loads(code[:-2], 0x1000, 0x24C), [])
    def test_sec1_count_cannot_cross_next_subtable(self):
        sec2 = bytearray(256)
        struct.pack_into('<4H', sec2, 0, 8, 104, 200, 216)
        sec1 = bytearray(64)
        struct.pack_into('<5H', sec1, 0, 10, 20, 65535, 65535, 10)
        struct.pack_into('<H', sec1, 10, 1)
        with self.assertRaises(ValueError):
            selected_rows(sec1, sec2, bytes(10))

    def test_type_filter_preserves_bad_reference(self):
        sec2 = bytearray(256)
        struct.pack_into('<4H', sec2, 0, 8, 104, 200, 216)
        sec3 = struct.pack('<5H', 10, 65535, 65535, 65535, 10) + struct.pack('<6H', 0x100, 0, 0, 0, 0, 0)
        sec1 = bytearray(struct.pack('<5H', 10, 65535, 65535, 65535, 10) + struct.pack('<H', 3) + bytes(66))
        struct.pack_into('<3H', sec1, 12, 0, 0, 1)
        struct.pack_into('<3H', sec1, 34, 1, 0, 0)
        struct.pack_into('<3H', sec1, 56, 1, 0, 3)
        rows = selected_rows(sec1, sec2, sec3)
        self.assertEqual([r['sec1_record'] for r in rows], [0, 2])
        self.assertEqual([r['status'] for r in rows], ['within_block1', 'outside_block1'])

    def test_pc_alignment_register_and_bounds(self):
        code = struct.pack('<HHI', 0xD300, 0x430B, 0x12345678)
        self.assertEqual(adjacent_calls(code, 0x1000, [0x12345678])[0]['pool'], '0x1004')
        self.assertEqual(adjacent_calls(code[:6], 0x1000, [0x12345678]), [])
        self.assertEqual(adjacent_calls(struct.pack('<HHI', 0xD300, 0x420B, 0x12345678), 0x1000, [0x12345678]), [])

    def test_one_based_byte_index_and_zero_wrap(self):
        sec2 = bytearray(256)
        struct.pack_into('<4H', sec2, 0, 8, 104, 200, 216)
        struct.pack_into('<h', sec2, 106, -12)
        sec3 = struct.pack('<5H', 10, 65535, 65535, 65535, 10) + struct.pack('<6H', 0x100, 0, 0, 0, 0, 0)
        rows = candidate_rows(sec2, sec3)
        self.assertEqual(rows[0]['sec2_word1_s16'], -12)
        self.assertEqual(rows[1]['sec2_index'], 255)
        self.assertFalse(rows[1]['within_block1'])
