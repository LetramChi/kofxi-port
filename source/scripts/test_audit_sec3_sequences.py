import struct
import tempfile
import unittest
from pathlib import Path

from audit_sec3_sequences import audit


class AuditSec3SequencesTests(unittest.TestCase):
    def test_validates_offsets_and_payloads(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            header = struct.pack('<III', 0, 0xFFFFFFFF, 0)
            sec3 = struct.pack('<3H', 8, 10, 0xFFFF) + bytes([1, 2, 3, 0xFF, 4, 5])
            # Directory contains only Sec3; place it after the terminator.
            directory = struct.pack('<I', 1) + struct.pack('<I', (3 << 24) | 12) + struct.pack('<I', 0xFFFFFFFF)
            (root / 'a.UNI').write_bytes(directory + sec3)
            result = audit(root)
        self.assertEqual(result['files'], 1)
        row = result['rows'][0]
        self.assertTrue(row['terminator'])
        self.assertTrue(row['offsets_valid'])
        self.assertTrue(row['offsets_monotonic'])
        self.assertEqual(row['offset_count'], 2)

    def test_missing_sec3_is_excluded(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'a.UNI').write_bytes(struct.pack('<III', 0, 0xFFFFFFFF, 0))
            result = audit(root)
        self.assertEqual(result['files'], 0)
        self.assertEqual(result['excluded'][0]['reason'], 'missing Sec3')


if __name__ == '__main__':
    unittest.main()
