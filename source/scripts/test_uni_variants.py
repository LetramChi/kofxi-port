import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parents[1] / "src"))
from pal_uni_parser import UNIFile


class VariantTests(unittest.TestCase):
    def test_corpus_variants_parse_without_old_config_assumption(self):
        root = Path(__file__).parents[1] / "fs_extracted"
        expected = {
            "0083_0028.UNI": (9, None),
            "0087_0030.UNI": (4, None),
            "0089_0031.UNI": (4, None),
        }
        for name, (entries, config) in expected.items():
            uni = UNIFile.parse((root / name).read_bytes())
            self.assertEqual((uni.num_entries, uni.config_offset), (entries, config))
            self.assertIn(10, uni.sections)

    def test_malformed_directory_is_rejected(self):
        raw = struct.pack("<4I", 1, 0x01000010, 0, 0) + b"x"
        with self.assertRaises(ValueError):
            UNIFile.parse(raw)


if __name__ == "__main__":
    unittest.main()
