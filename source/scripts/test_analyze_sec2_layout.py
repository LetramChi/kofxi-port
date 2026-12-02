import tempfile
import unittest
from pathlib import Path
import struct

from analyze_sec2_layout import analyze


class AnalyzeSec2LayoutTests(unittest.TestCase):
    def test_empty_corpus_is_safe(self):
        with tempfile.TemporaryDirectory() as td:
            result = analyze(Path(td))
        self.assertEqual(result["files"], 0)
        self.assertEqual(len(result["blocks"]), 4)
        self.assertFalse(any(f['constant'] for f in result['fields']))

    def test_field_variation_signed_values_and_layout_rejection(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            header = struct.pack('<III', 1, 0x0200000C, 0xFFFFFFFF)
            data = bytearray(256)
            struct.pack_into('<4H', data, 0, 8, 104, 200, 216)
            (root / 'a.UNI').write_bytes(header + data)
            struct.pack_into('<H', data, 8, 65535)
            (root / 'b.UNI').write_bytes(header + data)
            struct.pack_into('<H', data, 0, 10)
            (root / 'bad.UNI').write_bytes(header + data)
            result = analyze(root)
        self.assertEqual(result['files'], 2)
        self.assertEqual(len(result['excluded']), 1)
        self.assertEqual(len(result['fields']), 124)
        first = result['fields'][0]
        self.assertEqual(first['values'], {0: 1, 65535: 1})
        self.assertEqual((first['s16_min'], first['s16_max']), (-1, 0))
        self.assertFalse(first['constant'])
        self.assertTrue(result['fields'][1]['constant'])


if __name__ == "__main__":
    unittest.main()
