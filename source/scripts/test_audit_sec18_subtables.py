import struct
import unittest

from audit_sec18_subtables import parse_subtables


class Sec18SubtableTests(unittest.TestCase):
    def test_split_six_subtable_directory(self):
        data = bytearray(0x40)
        struct.pack_into("<H", data, 0, 0x10)
        for index, rel in enumerate((0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20)):
            struct.pack_into("<H", data, 0x10 + index * 2, rel)
        result = parse_subtables(bytes(data))
        self.assertIsNotNone(result)
        self.assertEqual(result["subtables"][0]["offset"], 0x1C)
        self.assertEqual(result["subtables"][4]["size"], 4)
        self.assertEqual(result["subtables"][0]["distinct_byte_count"], 1)
        self.assertEqual(result["subtables"][0]["stride6_byte_columns"], [])

    def test_rejects_unsorted_offsets(self):
        data = bytearray(0x40)
        struct.pack_into("<H", data, 0, 0x10)
        for index, rel in enumerate((0x20, 0x10, 0x14, 0x18, 0x1C, 0x24)):
            struct.pack_into("<H", data, 0x10 + index * 2, rel)
        self.assertIsNone(parse_subtables(bytes(data)))


if __name__ == "__main__":
    unittest.main()
