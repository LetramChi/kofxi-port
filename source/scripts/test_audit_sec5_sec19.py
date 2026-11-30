import struct
import unittest

from audit_sec5_sec19 import parse_sec5, parse_sec4, parse_sec19


class Sec5Sec19Tests(unittest.TestCase):
    def test_sec5_dispatch_fields(self):
        data = bytearray(0x1A)
        struct.pack_into("<H", data, 0x10, 2)
        struct.pack_into("<H", data, 0x16, 7)
        data[0x18:0x1A] = bytes((1, 3))
        self.assertEqual(parse_sec5(bytes(data)),
                         [{"action_id": 0, "sec4_entry": 7, "type": 1, "slot": 3}])

    def test_sec5_uses_primary_capacity_for_extended_variant(self):
        data = bytearray(0x16 + 4 + 0x1000)
        struct.pack_into("<H", data, 0x10, 2)
        self.assertEqual(len(parse_sec5(bytes(data))), 1)

    def test_sec4_a001(self):
        data = struct.pack("<6H", 1, 2, 0xFFFF, 0xA001, 12, 0xA05C)
        self.assertEqual(parse_sec4(data), [[12]])

    def test_sec19_categories(self):
        data = bytearray(0x19)
        struct.pack_into("<H", data, 0, 0x10)
        data[0x10] = 0xFF
        struct.pack_into("<H", data, 0x12, 0)
        self.assertEqual(parse_sec19(bytes(data), 1), [[]])


if __name__ == "__main__":
    unittest.main()
