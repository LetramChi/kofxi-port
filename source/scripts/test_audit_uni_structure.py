import struct
import unittest

from audit_uni_structure import directory, offset_table, script_table, sec10_coverage


class AuditTests(unittest.TestCase):
    def test_header_without_configuration_entry(self):
        raw = struct.pack("<4I", 1, (10 << 24) | 16, 0xFFFFFFFF, 0) + b"payload"
        count, config, sections = directory(raw)
        self.assertEqual(count, 1)
        self.assertIsNone(config)
        self.assertEqual(sections[10], (16, b"payload"))

    def test_header_with_configuration_entry(self):
        raw = struct.pack("<4I", 2, 16, (10 << 24) | 20, 0xFFFFFFFF) + b"confdata"
        _, config, sections = directory(raw)
        self.assertEqual(config, 16)
        self.assertEqual(sections[10], (20, b"data"))

    def test_reject_invalid_directory(self):
        for raw in (b"", struct.pack("<I", 100),
                    struct.pack("<4I", 2, 16, 16, 0xFFFFFFFF)):
            with self.assertRaises(ValueError):
                directory(raw)

    def test_offset_hypothesis_negative_control(self):
        self.assertTrue(offset_table(struct.pack("<4H", 4, 6, 42, 43))["valid"])
        self.assertFalse(offset_table(struct.pack("<4H", 4, 9, 42, 43))["valid"])

    def test_script_relative_base_and_candidate(self):
        raw = struct.pack("<6H", 1, 2, 0xFFFF, 0xA001, 12, 0xA05C)
        table = script_table(raw)
        self.assertTrue(table["valid"])
        self.assertEqual(table["scripts"][0]["a001_candidates"],
                         [{"offset": 6, "anim_id": 12}])
        self.assertFalse(script_table(struct.pack("<3H", 1, 100, 0))["valid"])

    def test_coverage_keeps_short_tail_as_opaque_extras(self):
        data = bytearray(0x1004)
        struct.pack_into("<I", data, 0, 1024)
        for i in range(1024):
            struct.pack_into("<I", data, 4 + i * 4, 0x1004 if i == 0 else 0x101A)
        frame = bytearray(20)
        frame[0], frame[4] = 2, 7
        data.extend(frame + b"\x01\x02")
        cov = sec10_coverage(data)
        # El parser camina el record como el runtime: los dos bytes finales ya
        # no quedan sin reclamar, los recoge el "extra" opaco del ultimo record.
        self.assertEqual(cov["bytes"]["unclaimed"], 0)
        self.assertEqual(cov["bytes"]["headers"], 20)
        self.assertEqual(cov["bytes"]["opaque_extras"], 2)
        self.assertEqual(sum(cov["bytes"].values()), len(data))
        self.assertEqual(cov["overlap_bytes"], 0)

    def test_coverage_counts_bytes_outside_every_animation(self):
        data = bytearray(0x1004)
        struct.pack_into("<I", data, 0, 1024)
        for i in range(1024):
            struct.pack_into("<I", data, 4 + i * 4, 0x1004 if i == 0 else 0x101A)
        frame = bytearray(20)
        frame[0], frame[4] = 2, 7
        data.extend(frame + b"\x01\x02" + b"\x00" * 10)
        cov = sec10_coverage(data)
        self.assertEqual(cov["bytes"]["unclaimed"], 10)
        self.assertEqual(cov["bytes"]["headers"], 20)
        self.assertEqual(cov["overlap_bytes"], 0)

    def test_capacity_is_not_assumed(self):
        result = sec10_coverage(struct.pack("<I", 64) + bytes(5000))
        self.assertNotIn("error", result)
        self.assertEqual(result["size"], 5004)


if __name__ == "__main__":
    unittest.main()
