"""Pruebas deterministas para el emparejamiento SH-4 ↔ MIPS por cadenas."""

import struct
import sys
import unittest
from pathlib import Path


REPO = Path(__file__).resolve().parents[2]
if str(REPO) not in sys.path:
    sys.path.insert(0, str(REPO))

from scripts.kofxi import pair_ps2_strings as pp  # noqa: E402


MIPS_BASE = 0x00100000


def _lui(rt, imm):
    return 0x3C000000 | rt << 16 | imm


def _addiu(rt, rs, imm):
    return 0x24000000 | rs << 21 | rt << 16 | (imm & 0xFFFF)


def _elf(words, data):
    """ELF mínimo: un PT_LOAD en MIPS_BASE con `words` seguido de `data`."""
    seg = struct.pack(f"<{len(words)}I", *words) + data
    seg += b"\x00" * (-len(seg) % 4)
    phoff, foff = 0x34, 0x100
    elf = bytearray(foff + len(seg))
    elf[:4] = b"\x7fELF"
    struct.pack_into("<I", elf, 0x1C, phoff)
    struct.pack_into("<HH", elf, 0x2A, 0x20, 1)
    struct.pack_into("<IIIII", elf, phoff, 1, foff, MIPS_BASE, MIPS_BASE, len(seg))
    elf[foff:] = seg
    return bytes(elf)


class ReadCString(unittest.TestCase):
    def test_accepts_text_and_rejects_noise(self):
        buf = b"HPBAR\x00ab\x00\x01\x02\x03\x04\x0012:34\x00"
        self.assertEqual(pp.read_c_string(buf, 0), b"HPBAR")
        self.assertIsNone(pp.read_c_string(buf, 6))     # corta
        self.assertIsNone(pp.read_c_string(buf, 9))     # no imprimible
        self.assertIsNone(pp.read_c_string(buf, 14))    # sin letras

    def test_requires_terminator(self):
        self.assertIsNone(pp.read_c_string(b"A" * (pp.MAX_STRING_LEN + 8), 0))


class Sh4(unittest.TestCase):
    def test_movl_target_aligns_pc(self):
        # mov.l @(2,PC),r1 en pc impar de palabra: (pc & ~3) + 4 + 8
        self.assertEqual(pp.sh4_movl_target(0x8C010002, 0xD102), 0x8C01000C)
        self.assertEqual(pp.sh4_movl_target(0x8C010000, 0xD1FF), 0x8C010000 + 4 + 0x3FC)
        self.assertIsNone(pp.sh4_movl_target(0x8C010000, 0x000B))

    def test_string_ref_through_pool(self):
        image = bytearray(0x400)
        code = 0x8C010000
        struct.pack_into("<II", image, 0x64, code, 0x200)
        off = lambda a: a - pp.SH4_IMAGE_BASE  # noqa: E731
        struct.pack_into("<H", image, off(code), 0xD101)         # mov.l @(1,PC),r1
        struct.pack_into("<I", image, off(code + 8), code + 0x40)  # pool
        image[off(code + 0x40):off(code + 0x46)] = b"TIMER\x00"
        self.assertEqual(pp.sh4_string_refs(bytes(image)), [(code, b"TIMER")])

    def test_prologue_includes_register_pushes(self):
        image = bytearray(0x400)
        code = 0x8C010000
        struct.pack_into("<II", image, 0x64, code, 0x40)
        off = code + 0x10 - pp.SH4_IMAGE_BASE
        # mov.l r14,@-r15 ; mov.l r13,@-r15 ; sts.l pr,@-r15
        struct.pack_into("<HHH", image, off, 0x2FE6, 0x2FD6, 0x4F22)
        self.assertEqual(pp.sh4_prologue_starts(bytes(image)), {code + 0x10})


class Mips(unittest.TestCase):
    def test_lui_addiu_with_negative_low_half(self):
        # Cadena en 0x0010FFF0 = (0x0011 << 16) + (-0x10): addiu con signo.
        target = 0x0010FFF0
        words = [_lui(4, 0x0011), 0, _addiu(4, 4, -0x10)]
        data_off = target - MIPS_BASE - 4 * len(words)
        elf = _elf(words, b"\x00" * data_off + b"LensFlare\x00")
        self.assertEqual(pp.mips_string_refs(elf, [MIPS_BASE]),
                         [(MIPS_BASE + 8, b"LensFlare")])

    def test_overwritten_register_drops_pending_lui(self):
        words = [_lui(4, 0x0010), _addiu(4, 0, 0), _addiu(5, 4, 0x20)]
        elf = _elf(words, b"\x00" * 0x14 + b"EFFECT\x00")
        self.assertEqual(pp.mips_string_refs(elf, [MIPS_BASE]), [])

    def test_function_starts_filter_stray_jal(self):
        prologue = 0x27BDFFE0                     # addiu sp, sp, -0x20
        words = [prologue, pp.MIPS_JR_RA, 0,
                 0x03E00008, 0,                   # termina otra función en +0x10
                 0,                               # destino creíble: +0x14 (jr ra en -8)
                 0x0C000000 | (MIPS_BASE + 0x14) >> 2,
                 0x0C000000 | (MIPS_BASE + 0x1C) >> 2]  # destino sin evidencia
        starts = pp.mips_function_starts(words, MIPS_BASE)
        self.assertIn(MIPS_BASE + 0x14, starts)
        self.assertNotIn(MIPS_BASE + 0x1C, starts)


class Pairing(unittest.TestCase):
    def test_confidence_and_exclusivity(self):
        sh4 = {b"A1": {1: [1]}, b"A2": {1: [2]}, b"M1": {2: [3]},
               b"X1": {3: [4]}, b"X2": {3: [5]}, b"shared": {1: [6], 2: [7]}}
        mips = {b"A1": {10: [1]}, b"A2": {10: [2]}, b"M1": {20: [3]},
                b"X1": {30: [4]}, b"X2": {31: [5]}, b"shared": {10: [6]}}
        shared, unique, pairs, ambiguous = pp.pair(sh4, mips)
        self.assertEqual(len(shared), 6)
        self.assertNotIn(b"shared", unique)
        got = {(a, b): c for a, b, c, _ in pairs}
        self.assertEqual(got, {(1, 10): "A", (2, 20): "M"})
        self.assertEqual({(a, b) for a, b, _, _ in ambiguous}, {(3, 30), (3, 31)})


if __name__ == "__main__":
    unittest.main()
