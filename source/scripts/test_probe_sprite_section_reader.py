import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from pal_uni_parser import UNIFile


class SpriteProbeInputTests(unittest.TestCase):
    def test_ash_probe_sections_have_first_record(self):
        uni = UNIFile.parse(Path("fs_extracted/0004_0000.UNI").read_bytes())
        self.assertEqual(len(uni.sections[12].data), 32)
        self.assertGreater(len(uni.sosb_13.pages), 0)
        self.assertGreater(len(uni.sosb_15.pages), 0)
        self.assertGreaterEqual(len(uni.sections[14].data), 6)
        self.assertGreaterEqual(len(uni.sections[16].data), 6)
        self.assertGreaterEqual(len(uni.sections[17].data), 6)
        self.assertGreaterEqual(len(uni.sections[20].data), 6)
        self.assertGreaterEqual(len(uni.sections[18].data), 0x20)


if __name__ == "__main__":
    unittest.main()
