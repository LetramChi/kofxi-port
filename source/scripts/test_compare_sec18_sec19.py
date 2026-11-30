import struct
import unittest

from compare_sec18_sec19 import compare


def indirect(records):
    table = bytearray(2 + 2 * len(records))
    struct.pack_into("<H", table, 0, len(records))
    cursor = len(table)
    payload = bytearray()
    for i, record in enumerate(records):
        struct.pack_into("<H", table, 2 + 2 * i, cursor)
        payload.extend(record)
        cursor += len(record)
    return bytes(table + payload)


class Sec18Sec19Tests(unittest.TestCase):
    def test_empty_matches_do_not_count_as_nonempty_match(self):
        left = indirect([b"\xff", b"\x10\xff"])
        right = indirect([b"\xff", b"\x20\xff"])
        # Sec18 directory points subtable 6 at offset 0x1C.
        sec18 = bytearray(0x1C)
        struct.pack_into("<H", sec18, 0, 0x10)
        struct.pack_into("<H", sec18, 0x1A, 0x0C)
        sec18.extend(left)
        sec19 = bytearray(0x10)
        struct.pack_into("<H", sec19, 0, 0x10)
        sec19.extend(right)
        result = compare(bytes(sec18), bytes(sec19))
        self.assertEqual(result["exact_records"], 1)
        self.assertEqual(result["exact_nonempty_records"], 0)
        self.assertEqual(result["sec18_count"], 2)

    def test_distinct_nonempty_tables(self):
        left = indirect([b"\x01\xff"])
        right = indirect([b"\x02\xff"])
        sec18 = bytearray(0x1C)
        struct.pack_into("<H", sec18, 0, 0x10)
        struct.pack_into("<H", sec18, 0x1A, 0x0C)
        sec18.extend(left)
        sec19 = bytearray(0x10)
        struct.pack_into("<H", sec19, 0, 0x10)
        sec19.extend(right)
        self.assertEqual(compare(bytes(sec18), bytes(sec19))["exact_nonempty_records"], 0)


if __name__ == "__main__":
    unittest.main()
