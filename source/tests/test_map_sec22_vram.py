"""Unit tests for the Sec22 -> VRAM content mapper."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

import map_sec22_vram as mapper  # noqa: E402


class Sec22VramMapTests(unittest.TestCase):
    def test_index_finds_aligned_tile(self):
        tile = bytes(range(32))
        vram = bytearray(128)
        vram[64:96] = tile
        index = mapper.build_index(bytes(vram))
        self.assertEqual(mapper.find(index, bytes(vram), tile), 64)

    def test_index_skips_unaligned_copy(self):
        tile = bytes(range(32))
        vram = bytearray(128)
        vram[65:97] = tile  # not 32-byte aligned: the index only sees aligned windows
        index = mapper.build_index(bytes(vram))
        self.assertIsNone(mapper.find(index, bytes(vram), tile))

    def test_twiddle_is_a_nibble_permutation(self):
        def nibbles(data):
            return sorted([(b >> 4) & 0xF for b in data] + [b & 0xF for b in data])

        tile = bytes((i * 7 + 3) & 0xFF for i in range(32))
        out = mapper.twiddled(tile)
        self.assertEqual(len(out), 32)
        # Twiddling moves nibbles between byte positions, so compare the nibble multiset.
        self.assertEqual(nibbles(tile), nibbles(out))

    def test_find_reports_first_match(self):
        tile = bytes([0xAA]) * 32
        vram = bytearray(96)
        vram[32:64] = tile
        vram[64:96] = tile
        index = mapper.build_index(bytes(vram))
        self.assertEqual(mapper.find(index, bytes(vram), tile), 32)


if __name__ == "__main__":
    unittest.main()
