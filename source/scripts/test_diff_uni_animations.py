import struct
import unittest

from diff_uni_animations import compare, snapshot
from pal_uni_parser import parse_animation_table


def animation(records):
    data = bytearray(0x1004)
    struct.pack_into("<I", data, 0, 1024)
    end = 0x1004 + sum(len(r) for r in records)
    for i in range(1024):
        struct.pack_into("<I", data, 4 + 4 * i, 0x1004 if i == 0 else end)
    data.extend(b"".join(records))
    return snapshot(data, parse_animation_table(data)[0])


def record(fid, duration=2, tail=b"", unknown=0):
    raw = bytearray(20)
    raw[0], raw[1], raw[3], raw[4] = duration, 0x20, unknown, 7
    struct.pack_into("<HHH", raw, 12, 1000, 112, fid)
    return bytes(raw) + tail


class DiffTests(unittest.TestCase):
    def test_identity(self):
        a = animation([record(0), record(1)])
        self.assertEqual(compare(a, a)["changes"], [])

    def test_duration_and_unknown_byte(self):
        report = compare(animation([record(0)]), animation([record(0, 5, unknown=9)]))
        self.assertEqual(report["changes"][0]["fields"], {
            "duration": {"before": 2, "after": 5},
            "unknown_header_3": {"before": 0, "after": 9}})

    def test_short_final_extra_is_not_lost(self):
        a = animation([record(0, tail=b"\x11\x22")])
        b = animation([record(0, tail=b"\x11\x33")])
        self.assertEqual(compare(a, b)["changes"][0]["fields"]["extra_raw"],
                         {"before": "1122", "after": "1133"})

    def test_insertion_does_not_shift_all_records(self):
        a = animation([record(0), record(2)])
        b = animation([record(0), record(1), record(2)])
        changes = compare(a, b)["changes"]
        self.assertEqual(len(changes), 1)
        self.assertEqual(changes[0]["kind"], "inserted")
        self.assertEqual(changes[0]["right"]["tick"], 2)
        self.assertEqual(compare(b, a)["changes"][0]["kind"], "deleted")


if __name__ == "__main__":
    unittest.main()
