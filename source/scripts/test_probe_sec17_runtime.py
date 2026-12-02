import unittest

from probe_sec17_runtime import BREAKPOINTS, READER, valid_ram


class Sec17RuntimeProbeTests(unittest.TestCase):
    def test_breakpoints_are_distinct_and_named(self):
        self.assertEqual(BREAKPOINTS[READER], "uni_sec17_read_signed_byte")
        self.assertEqual(len(BREAKPOINTS), len(set(BREAKPOINTS)))

    def test_ram_pointer_filter(self):
        self.assertTrue(valid_ram(0x8C196D3C))
        self.assertFalse(valid_ram(0x00000000))
        self.assertFalse(valid_ram(0x8D000000))


if __name__ == "__main__":
    unittest.main()
