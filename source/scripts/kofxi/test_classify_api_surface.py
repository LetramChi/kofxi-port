"""Pruebas deterministas para las reglas de classify_api_surface."""

import struct
import sys
import unittest
from pathlib import Path


REPO = Path(__file__).resolve().parents[2]
if str(REPO) not in sys.path:
    sys.path.insert(0, str(REPO))

from scripts.kofxi import classify_api_surface as ca  # noqa: E402
from scripts.kofxi import pair_ps2_strings as ps  # noqa: E402


class HwOf(unittest.TestCase):
    def test_p2_registers(self):
        self.assertEqual(ca.hw_of(0xA05F8008), ("gfx", "PVR core/SPG"))
        self.assertEqual(ca.hw_of(0xA0700000), ("audio", "AICA regs"))
        self.assertEqual(ca.hw_of(0xA05F6C04), ("input", "Maple"))
        self.assertEqual(ca.hw_of(0xA05F7418), ("storage", "GD/G1"))
        self.assertEqual(ca.hw_of(0xA0200010), ("storage", "SRAM backup"))
        self.assertEqual(ca.hw_of(0xFFD8000C), ("system", "SH-4 TMU/RTC"))
        self.assertEqual(ca.hw_of(0xFFE80000), ("debug", "SH-4 SCIF"))

    def test_rejects_ambiguous_constants(self):
        self.assertIsNone(ca.hw_of(0x00800000))    # máscara física, no AICA RAM
        self.assertIsNone(ca.hw_of(0xA0000000))    # base P2, no flash
        self.assertIsNone(ca.hw_of(0x8C05F800))    # P1: RAM de código
        self.assertIsNone(ca.hw_of(0xFF000000))    # máscara de alfa, no CCN
        self.assertIsNone(ca.hw_of(0xFFFF0000))

    def test_ta_fifo_physical_bases(self):
        self.assertEqual(ca.hw_of(0x10000000), ("gfx", "TA FIFO"))
        self.assertEqual(ca.hw_of(0x11000000), ("gfx", "TA FIFO"))
        self.assertIsNone(ca.hw_of(0x10000004))

    def test_high_mask(self):
        self.assertTrue(ca.is_high_mask(0xFFFFFF00))
        self.assertFalse(ca.is_high_mask(0xFF0000FF))
        self.assertFalse(ca.is_high_mask(0))


class Names(unittest.TestCase):
    def test_priority_documented_then_module_then_prefix_then_strings(self):
        self.assertEqual(ca.classify_name("gfx_x", set(), 0x8C0F91BC), "input")
        self.assertEqual(ca.classify_name(None, set(), 0x8C03E954), "storage")
        self.assertEqual(ca.classify_name("libc_rand", set(), 0x8C0FC8B8), "libc")
        self.assertEqual(ca.classify_name(None, {"cvFsOpen #1:x"}, 0), "storage")
        self.assertEqual(ca.classify_name(None, {"E9040802:(adxf_ChkPrmPt)"}, 0), "audio")
        self.assertIsNone(ca.classify_name("FUN_8c012345", {"HPBAR"}, 0))

    def test_footprint_priority(self):
        from collections import Counter
        fp = Counter({("system", "SH-4 TMU/RTC"): 3, ("gfx", "VRAM"): 1})
        self.assertEqual(ca.classify(fp), "gfx")
        self.assertIsNone(ca.classify(Counter()))


class Scans(unittest.TestCase):
    def _image(self, halfwords):
        image = bytearray(0x400)
        struct.pack_into("<II", image, 0x64, 0x8C010000, 0x200)
        for addr, hw in halfwords.items():
            struct.pack_into("<H", image, addr - ps.SH4_IMAGE_BASE, hw)
        return image

    def test_pool_words_are_not_instructions(self):
        base = 0x8C010000
        # mov.l @(1,PC),r1 carga el literal en base+8; ese literal contiene
        # 0x0002 (forma de `stc SR,r0`) y no debe contar como acceso a SR.
        image = self._image({base: 0xD101, base + 2: 0x000B, base + 8: 0x0002})
        pools = ca.pool_slots(bytes(image), base + 0x20)
        self.assertIn(base + 8, pools)
        feats = ca.insn_features(bytes(image), base, base + 0x10, pools)
        self.assertEqual(feats["sr"], 0)
        feats_raw = ca.insn_features(bytes(image), base, base + 0x10, set())
        self.assertEqual(feats_raw["sr"], 1)

    def test_movw_literal_slots(self):
        base = 0x8C010000
        image = self._image({base: 0x9103})       # mov.w @(3,PC),r1 -> base+4+6
        self.assertIn(base + 10, ca.pool_slots(bytes(image), base + 0x20))

    def test_fpu_and_vector_ops(self):
        base = 0x8C010000
        image = self._image({base: 0xF1FD,         # ftrv xmtrx, fv0
                             base + 2: 0xF0ED,     # fipr fv0, fv0
                             base + 4: 0xF00C})    # fmov
        feats = ca.insn_features(bytes(image), base, base + 6, set())
        self.assertEqual((feats["fpu"], feats["vec"]), (3, 2))

    def test_function_literals_skip_pools(self):
        base = 0x8C010000
        image = self._image({base: 0xD101})
        struct.pack_into("<I", image, base + 8 - ps.SH4_IMAGE_BASE, 0xA05F8008)
        pools = ca.pool_slots(bytes(image), base + 0x20)
        self.assertEqual(ca.function_literals(bytes(image), base, base + 0x10, pools),
                         [0xA05F8008])


if __name__ == "__main__":
    unittest.main()
