import struct
import unittest

from audit_sec4_opcodes import census, parse_sec4_entries


class Sec4OpcodeTests(unittest.TestCase):
    def test_entry_offsets_and_opcode_spans(self):
        # Two entries, offsets relative to the end of the offset table.
        words = [0xA001, 7, 0xA015, 0xA05C, 0xA01A, 1, 2, 0xA05C]
        data = bytearray(2 + 4 + len(words) * 2)
        struct.pack_into("<H", data, 0, 2)
        struct.pack_into("<HH", data, 2, 0, 8)
        for i, word in enumerate(words):
            struct.pack_into("<H", data, 6 + i * 2, word)
        entries = parse_sec4_entries(bytes(data))
        self.assertEqual(entries, [words[:4], words[4:]])
        result = census(entries)
        self.assertEqual(result["entries_without_A05C"], 0)
        self.assertEqual(result["entries_with_trailing_after_A05C"], 0)
        self.assertEqual(result["entries_with_only_FFFF_after_A05C"], 0)
        self.assertEqual(result["observed_operand_spans"]["0xA001"], {"1": 1})
        self.assertEqual(result["observed_operand_spans"]["0xA01A"], {"2": 1})

    def test_rejects_invalid_offset(self):
        data = struct.pack("<HHH", 1, 4, 0)
        self.assertEqual(parse_sec4_entries(data), [])


if __name__ == "__main__":
    unittest.main()
