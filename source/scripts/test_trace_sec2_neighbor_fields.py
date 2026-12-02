import struct
import unittest
from trace_sec2_neighbor_fields import neighbor_values, direct_pattern


class NeighborFieldTests(unittest.TestCase):
    def test_independent_source_words_and_mask(self):
        words = [0] * 11
        words[2], words[5] = 0xAB03, 0xF5C7
        row = neighbor_values(struct.pack('<11H', *words))
        self.assertEqual(row['output10_selector'], 0xAB)
        self.assertEqual(row['output8_mask'], 0x3500)
        words[0] = 0xFFFF
        self.assertEqual(neighbor_values(struct.pack('<11H', *words)), row)

    def test_direct_table_boundaries_and_specials(self):
        table = list(range(100, 132))
        for selector, expected in ((0, 0), (1, 0), (2, 100), (17, 115),
                                   (18, 1), (19, 116), (34, 131)):
            self.assertEqual(direct_pattern(selector, table), expected)
        for selector in (-1, 35, 255):
            with self.assertRaises(ValueError):
                direct_pattern(selector, table)

    def test_reject_incomplete_record_or_table(self):
        for size in (0, 21, 23):
            with self.assertRaises(ValueError):
                neighbor_values(bytes(size))
        with self.assertRaises(ValueError):
            direct_pattern(2, [1])


if __name__ == '__main__':
    unittest.main()
