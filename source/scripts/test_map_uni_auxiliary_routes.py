import struct
import unittest

from map_uni_auxiliary_routes import parse_auxiliary_index_table, parse_script_table


class AuxiliaryRouteTests(unittest.TestCase):
    def test_auxiliary_index_table(self):
        data = bytearray(0x14 + 2 * 4)
        struct.pack_into("<H", data, 0, 0x10)
        struct.pack_into("<H", data, 0x10, 2)
        struct.pack_into("<BBH", data, 0x14, 1, 0x43, 0)
        struct.pack_into("<BBH", data, 0x18, 1, 0x43, 1)
        result = parse_auxiliary_index_table(bytes(data))
        self.assertTrue(result["valid"])
        self.assertEqual([e["target"] for e in result["entries"]], [0, 1])

    def test_auxiliary_rejects_wrong_header(self):
        self.assertFalse(parse_auxiliary_index_table(bytes(32))["valid"])

    def test_script_table_finds_a001(self):
        data = struct.pack("<6H", 1, 2, 0xFFFF, 0xA001, 12, 0xA05C)
        result = parse_script_table(data)
        self.assertTrue(result["valid"])
        self.assertEqual(result["scripts"][0]["anim_ids"],
                         [{"offset": 6, "anim_id": 12}])


if __name__ == "__main__":
    unittest.main()
