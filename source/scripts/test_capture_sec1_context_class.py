#!/usr/bin/env python3
import struct
import sys
import unittest
from argparse import Namespace

sys.path.insert(0, "scripts")
from capture_sec1_context_class import action_fields, descriptor_resolution  # noqa: E402


class FakeClient:
    def __init__(self):
        self.memory = {}
        table = bytearray(12 * 4)
        for slot, base in enumerate((0x1000, 0x2000, 0)):
            struct.pack_into("<I", table, slot * 4, base)
        self.memory[0x8C217FD0] = bytes(table)
        for base, facing, action, char, category, anim_ptr in (
            (0x1000, 0, 91, 4, 2, 0x8C123456),
            (0x2000, 0x3C, 184, 5, 3, 0x8C654321),
        ):
            chunk = bytearray(0x210)
            chunk[0x8C] = facing
            struct.pack_into("<H", chunk, 0xEC, action)
            chunk[0xEA] = char
            chunk[0x204] = category
            struct.pack_into("<I", chunk, 0x200, anim_ptr)
            self.memory[base] = bytes(chunk)

    def read_mem(self, address, length):
        return self.memory[address][:length]


class DescriptorFakeClient:
    def __init__(self):
        self.memory = {}
        self.memory[0x8C35B058 + 0x0A] = bytes([2])
        struct.pack_into("<I", self._blob(0x8C35B1FC, 0x400), 2 * 0x98, 0x5000)
        struct.pack_into("<H", self._blob(0x5000, 0x20), 3 * 2, 0x20)
        struct.pack_into("<H", self._blob(0x5020, 0x20), 0, 0x10)
        byte_tail = bytearray(8)
        byte_tail[7] = 0x40
        self.memory[0x5080] = byte_tail

    def _blob(self, address, size):
        blob = bytearray(size)
        self.memory[address] = blob
        return blob

    def read_mem(self, address, length):
        if address in self.memory:
            return self.memory[address][:length]
        for base, blob in self.memory.items():
            if base <= address < base + len(blob):
                offset = address - base
                return blob[offset:offset + length]
        raise OSError(f"missing 0x{address:08X}")


def args(**overrides):
    values = dict(
        player_base=None,
        player_table=0x8C217FD0,
        action_offset=0xEC,
        char_offset=0xEA,
        category_offset=0x204,
    )
    values.update(overrides)
    return Namespace(**values)


class DynamicPlayerDiscoveryTests(unittest.TestCase):
    def test_discovers_table_and_marks_active_candidate(self):
        rows = action_fields(FakeClient(), args())
        self.assertEqual(rows["player_table"], 0x8C217FD0)
        self.assertEqual([p["base"] for p in rows["players"]], [0x1000, 0x2000])
        self.assertEqual(rows["players"][0]["actionID"], 91)
        self.assertTrue(rows["players"][0]["active_candidate"])
        self.assertFalse(rows["players"][1]["active_candidate"])

    def test_explicit_override_does_not_scan_table(self):
        rows = action_fields(FakeClient(), args(player_base=0x1000))
        self.assertEqual(rows["player_base"], 0x1000)
        self.assertEqual(len(rows["players"]), 1)
        self.assertEqual(rows["players"][0]["actionID"], 91)


class DescriptorResolutionTests(unittest.TestCase):
    def test_reconstructs_two_level_lookup(self):
        result = descriptor_resolution(DescriptorFakeClient(), 0x10A, 3, 7)
        self.assertEqual(result["descriptor_class"], 2)
        self.assertEqual(result["descriptor_base"], 0x5000)
        self.assertEqual(result["subtable_base"], 0x5020)
        self.assertEqual(result["record_base"], 0x5030)
        self.assertEqual(result["record_word0"], 7)
        self.assertEqual(result["record_byte_address"], 0x5087)
        self.assertEqual(result["record_byte"], 0x40)


if __name__ == "__main__":
    unittest.main()
