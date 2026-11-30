import unittest

from probe_sec3_reads import sec3_offsets, watch_ranges


class ProbeSec3ReadsTests(unittest.TestCase):
    def test_reads_twelve_offsets(self):
        offsets = [0x28 + index * 0x10 for index in range(12)]
        data = b"".join(value.to_bytes(2, "little") for value in offsets)
        data += (0xFFFF).to_bytes(2, "little")
        data += b"\0" * 0x100
        self.assertEqual(sec3_offsets(data), offsets)

    def test_rejects_wrong_directory_length(self):
        data = b"".join((value.to_bytes(2, "little") for value in (0x10, 0x20)))
        data += (0xFFFF).to_bytes(2, "little") + b"\0" * 32
        with self.assertRaises(ValueError):
            sec3_offsets(data)

    def test_full_watch_ranges_cover_payload_with_max_nine_bytes(self):
        ranges = watch_ranges(0x1000, 24, False)
        self.assertEqual(ranges, [(0x1000, 9), (0x1009, 9), (0x1012, 6)])

    def test_base_only_watch_is_small(self):
        self.assertEqual(watch_ranges(0x2000, 1152, True), [(0x2000, 4)])


if __name__ == "__main__":
    unittest.main()
