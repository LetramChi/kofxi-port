import struct
import unittest

from audit_sec1_subtable0 import parse_entries


class Sec1Subtable0Tests(unittest.TestCase):
    def test_parses_terminator_and_high_byte_join(self):
        data = bytearray(40)
        struct.pack_into("<5H", data, 0, 10, 18, 20, 22, 24)
        struct.pack_into("<3H", data, 10, 0x0180, 0x02C0, 0xFFFF)
        struct.pack_into("<H", data, 24, 3)
        result = parse_entries(bytes(data))
        self.assertEqual(result["terminator_index"], 2)
        self.assertTrue(result["entries"][0]["high_byte_in_subtable4"])
        self.assertTrue(result["entries"][1]["high_byte_in_subtable4"])

    def test_requires_terminator(self):
        data = bytearray(30)
        struct.pack_into("<5H", data, 0, 10, 18, 20, 22, 24)
        struct.pack_into("<4H", data, 10, 1, 2, 3, 4)
        struct.pack_into("<H", data, 24, 1)
        with self.assertRaises(ValueError):
            parse_entries(bytes(data))


if __name__ == "__main__":
    unittest.main()
