import struct
import unittest

from audit_sec18 import parse_sec18


class Sec18Tests(unittest.TestCase):
    def test_directory_and_subtable6_index(self):
        data = bytearray(0x50)
        struct.pack_into("<H", data, 0, 0x10)
        # Six relative directory offsets from base 0x10.
        for i, value in enumerate((0x0C, 0x14, 0x1C, 0x24, 0x2C, 0x34)):
            struct.pack_into("<H", data, 0x10 + 2 * i, value)
        sub6 = 0x44
        struct.pack_into("<H", data, sub6, 2)
        struct.pack_into("<HH", data, sub6 + 2, 6, 7)
        data[sub6 + 6:sub6 + 7] = b"\x10"
        data[sub6 + 7:sub6 + 8] = b"\xff"
        # Make the sixth subtable end at the end of the synthetic section.
        result = parse_sec18(bytes(data))
        self.assertIsNotNone(result)
        self.assertTrue(result["sub6_offsets_valid"])
        self.assertEqual(result["sub6_count"], 2)
        self.assertEqual(result["sub6_terminated_records"], 1)

    def test_rejects_bad_directory(self):
        data = bytearray(0x30)
        struct.pack_into("<H", data, 0, 0x10)
        struct.pack_into("<H", data, 0x10, 0xFFFF)
        self.assertIsNone(parse_sec18(bytes(data)))


if __name__ == "__main__":
    unittest.main()
