import unittest

from disassemble_uni_scripts import parse_script_entries


class UniScriptDisassemblyTests(unittest.TestCase):
    def test_preserves_commands_operands_and_terminator_padding(self):
        data = bytes.fromhex("0100 0000 01A0 2A00 1AA0 0100 5CA0 FFFF")
        entry = parse_script_entries(data)[0]
        self.assertEqual([c["opcode"] for c in entry["commands"]],
                         ["0xA001", "0xA01A", "0xA05C"])
        self.assertEqual(entry["commands"][0]["operands"], ["0x002A"])
        self.assertEqual(entry["commands"][1]["operands"], ["0x0001"])
        self.assertEqual(entry["trailing_words_after_terminator"], ["0xFFFF"])

    def test_rejects_non_monotonic_offsets(self):
        data = bytes.fromhex("0200 0200 0000 0000 0000")
        with self.assertRaises(ValueError):
            parse_script_entries(data)


if __name__ == "__main__":
    unittest.main()
