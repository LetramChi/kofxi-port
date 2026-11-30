import struct
import unittest

from audit_sec20 import parse_sec20


class Sec20Tests(unittest.TestCase):
    def test_parse_offset_and_u16_payload(self):
        data = bytearray(0x1C)
        struct.pack_into("<H", data, 0, 0x10)
        struct.pack_into("<HHHHHH", data, 0x10, 2, 0xFFBF, 0xFFFF, 4, 6, 8)
        result = parse_sec20(bytes(data))
        self.assertIsNotNone(result)
        self.assertEqual(result["u16_count"], 6)
        self.assertEqual(result["padding_ff_count"], 1)
        self.assertEqual(result["signed_min"], -65)

    def test_rejects_odd_payload(self):
        data = bytearray(0x11)
        struct.pack_into("<H", data, 0, 0x10)
        self.assertIsNone(parse_sec20(bytes(data)))


if __name__ == "__main__":
    unittest.main()
