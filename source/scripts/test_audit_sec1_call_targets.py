import struct
import unittest

from audit_sec1_call_targets import direct_bsr, long_loads


class Sec1CallTargetTests(unittest.TestCase):
    def test_resolves_adjacent_long_load_and_jsr(self):
        base = 0x1000
        target = 0x12345678
        code = bytearray(16)
        struct.pack_into("<H", code, 0, 0xD000)
        struct.pack_into("<H", code, 2, 0x400B)
        struct.pack_into("<I", code, 4, target)
        rows = long_loads(bytes(code), target, base)
        self.assertEqual(rows[0]["call"], "0x1002")

    def test_resolves_signed_bsr(self):
        base = 0x1000
        # bsr -2: target = 0x1000 + 0 + 4 - 4 = 0x1000
        self.assertEqual(direct_bsr(struct.pack("<H", 0xBFFE), base, base), ["0x1000"])


if __name__ == "__main__":
    unittest.main()
