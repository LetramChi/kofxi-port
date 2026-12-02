import unittest

from capture_sec18_load import DEFAULT_OFFSETS, parse_entries


class Sec18LoadProbeTests(unittest.TestCase):
    def test_parse_entries_accepts_decimal_and_hex(self):
        self.assertEqual(parse_entries("0,0x1,15"), [0, 1, 15])

    def test_known_records_match_third_block(self):
        self.assertEqual(DEFAULT_OFFSETS[0], 0xB8C)
        self.assertEqual(DEFAULT_OFFSETS[15], 0xC04)


if __name__ == "__main__":
    unittest.main()
