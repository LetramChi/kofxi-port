import struct
import tempfile
import unittest
from pathlib import Path

from audit_sec2_corpus import audit


class AuditSec2CorpusTests(unittest.TestCase):
    def test_separates_256_and_320_variants(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            header = struct.pack('<III', 1, 0x0200000C, 0xFFFFFFFF)
            for name, size in [('a.UNI', 256), ('b.UNI', 320)]:
                data = bytearray(size)
                struct.pack_into('<4H', data, 0, 8, 104, 200, 216)
                (root / name).write_bytes(header + data)
            result = audit(root)
        self.assertEqual(result['size_counts'], {256: 1, 320: 1})
        variant = next(row for row in result['rows'] if row['size'] == 320)
        self.assertEqual(variant['regions'][-1]['size'], 104)
        self.assertEqual(variant['regions'][-1]['nonzero_nonff_bytes'], 0)
        self.assertTrue(variant['header_expected'])

    def test_missing_sec2_is_excluded(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            header = struct.pack('<III', 0, 0xFFFFFFFF, 0)
            (root / 'missing.UNI').write_bytes(header)
            result = audit(root)
        self.assertEqual(result['files_with_sec2'], 0)
        self.assertEqual(result['excluded'][0]['reason'], 'missing Sec2')


if __name__ == '__main__':
    unittest.main()
