import struct
import unittest

try:
    from audit_player_f7_access import audit
except ModuleNotFoundError:  # direct invocation from repository root
    from scripts.audit_player_f7_access import audit


class PlayerF7AccessTests(unittest.TestCase):
    def test_adjacent_indexed_read_and_write(self):
        image = bytearray(0x200)
        # RAM 0x8C010020 maps to file offset 0x120 with the default mapping.
        struct.pack_into("<H", image, 0x120, 0x00F7)
        lines = [
            "8C010020: mov.w 0x8c010020,r0",
            "8C010022: mov.b @(r0,r4),r5",
            "8C010024: mov.w 0x8c010020,r0",
            "8C010026: mov.b r2,@(r0,r3)",
        ]
        result = audit(lines, image, ram_base=0x8C010000, image_offset=0x100)
        self.assertEqual(len(result["reads"]), 1)
        self.assertEqual(len(result["writes"]), 1)
        self.assertEqual(result["writes"][0]["base_register"], "r3")
        self.assertEqual(result["registry_link"]["initializer"], "0x8C07961E")
        self.assertIn("0xF7", result["registry_link"]["initialized_offsets"])

    def test_other_literal_is_ignored(self):
        image = bytearray(0x200)
        struct.pack_into("<H", image, 0x120, 0x00F6)
        lines = [
            "8C010020: mov.w 0x8c010020,r0",
            "8C010022: mov.b r2,@(r0,r3)",
        ]
        self.assertEqual(audit(lines, image)["writes"], [])


if __name__ == "__main__":
    unittest.main()
