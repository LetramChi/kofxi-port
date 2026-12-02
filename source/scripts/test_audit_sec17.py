import struct
import unittest

try:
    from audit_sec17 import parse_sec17
except ModuleNotFoundError:
    from scripts.audit_sec17 import parse_sec17


class Sec17Tests(unittest.TestCase):
    def test_outer_spans_and_nested_table(self):
        data = bytearray(120)
        struct.pack_into("<HHHH", data, 0, 8, 80, 100, 0xFFFF)
        struct.pack_into("<HHHHHHHH", data, 8, 16, 32, 0xFFFF, 0xFFFF,
                         0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF)
        result = parse_sec17(bytes(data))
        self.assertTrue(result["valid"])
        self.assertEqual([span["size"] for span in result["spans"]], [72, 20, 20])
        self.assertEqual(result["spans"][0]["nested_table"]["table_bytes"], 16)
        self.assertEqual(result["consumer_contract"][0]["nested_rows"][1]["max_byte_offset"], 39)
        self.assertEqual(result["consumer_contract"][1]["alternate_max_byte_offset"], 19)

    def test_sentinel_entries_are_absent(self):
        data = bytearray(48)
        struct.pack_into("<HHHH", data, 0, 8, 0xFFFF, 0xFFFF, 0xFFFF)
        result = parse_sec17(bytes(data))
        self.assertTrue(result["valid"])
        self.assertEqual(result["outer"]["sentinels"], 3)
        self.assertEqual(len(result["spans"]), 1)


if __name__ == "__main__":
    unittest.main()
