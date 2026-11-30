import struct
import unittest

try:
    from audit_sec4_action_links import parse_sec4, parse_sec5
except ModuleNotFoundError:
    from scripts.audit_sec4_action_links import parse_sec4, parse_sec5


class Sec4ActionLinkTests(unittest.TestCase):
    def test_sec4_parser_and_sec5_link_shape(self):
        sec4 = struct.pack("<H", 2) + struct.pack("<2H", 0, 4)
        # base=6; first script at 6: A001, id 3; second at 10: A05C.
        sec4 += struct.pack("<4H", 0xA001, 3, 0xA05C, 0xFFFF)
        self.assertEqual(parse_sec4(sec4), [[0xA001, 3], [0xA05C, 0xFFFF]])

        sec5 = bytearray(0x16 + 4)
        struct.pack_into("<H", sec5, 0x10, 2)
        struct.pack_into("<HBB", sec5, 0x16, 0, 1, 0)
        self.assertEqual(parse_sec5(bytes(sec5))[0]["sec4_entry"], 0)

    def test_invalid_table_rejected(self):
        self.assertEqual(parse_sec4(struct.pack("<H", 0)), [])
        self.assertEqual(parse_sec5(bytes(0x16)), [])


if __name__ == "__main__":
    unittest.main()
