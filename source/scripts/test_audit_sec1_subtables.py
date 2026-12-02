import struct
import tempfile
import unittest
from pathlib import Path

from audit_sec1_subtables import audit


class Sec1SubtableTests(unittest.TestCase):
    def test_five_offsets_and_record_tail(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            data = bytearray(10 + 8 + 2 + 22 * 1 + 4)
            struct.pack_into('<5H', data, 0, 10, 12, 14, 16, 18)
            struct.pack_into('<H', data, 18, 1)
            directory = struct.pack('<III', 1, (1 << 24) | 12, 0xFFFFFFFF)
            (root / 'a.UNI').write_bytes(directory + data)
            result = audit(root)
        row = result['rows'][0]
        self.assertTrue(row['offsets_valid'])
        self.assertTrue(row['offsets_monotonic'])
        self.assertEqual(row['subtable4_count'], 1)
        self.assertEqual(row['subtable4_trailing_bytes'], 4)
        self.assertEqual(row['subtables'][0]['sentinel_count'], 0)
        self.assertEqual(row['subtables'][4]['u16_count'], 14)

    def test_missing_sec1_is_excluded(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'a.UNI').write_bytes(struct.pack('<III', 0, 0xFFFFFFFF, 0))
            result = audit(root)
        self.assertEqual(result['files'], 0)
        self.assertEqual(result['excluded'][0]['reason'], 'missing Sec1')


if __name__ == '__main__':
    unittest.main()
