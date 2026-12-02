"""Pruebas del port del parche Mad Gear a track04.iso de la GDI."""
import importlib.util
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "scripts/kofxi/port_madgear_to_gdi.py"


def load_module():
    spec = importlib.util.spec_from_file_location("port_madgear_to_gdi", SCRIPT)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class PortMadGearTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.mod = load_module()

    def make_images(self):
        original = bytearray(0x400)
        for i in range(len(original)):
            original[i] = i & 0xFF
        modified = bytearray(original)
        modified[0x200:0x202] = b"\xAA\xBB"
        modified[0x300:0x302] = b"\xCC\xDD"
        track04 = bytes(original[0x100:0x400])
        return original, modified, track04

    def test_word_diff_offsets(self):
        original, modified, _ = self.make_images()
        self.assertEqual(self.mod.word_diff_offsets(original, modified), [0x200, 0x300])

    def test_port_applies_both_words(self):
        original, modified, track04 = self.make_images()
        patched, applied, same, conflicts = self.mod.port_epr_diffs(
            track04, original, modified)
        self.assertEqual((applied, same, conflicts), (2, 0, []))
        self.assertEqual(patched[0x100:0x102], modified[0x200:0x202])
        self.assertEqual(patched[0x200:0x202], modified[0x300:0x302])

    def test_port_skips_already_applied(self):
        original, modified, track04 = self.make_images()
        track04 = bytearray(track04)
        track04[0x100:0x102] = modified[0x200:0x202]
        patched, applied, same, conflicts = self.mod.port_epr_diffs(
            bytes(track04), original, modified)
        self.assertEqual((applied, same, conflicts), (1, 1, []))
        expected = bytearray(track04)
        expected[0x200:0x202] = modified[0x300:0x302]
        self.assertEqual(patched, bytes(expected))

    def test_port_reports_conflict(self):
        original, modified, track04 = self.make_images()
        track04 = bytearray(track04)
        track04[0x100:0x102] = b"\x00\x00"
        _, applied, same, conflicts = self.mod.port_epr_diffs(
            bytes(track04), original, modified)
        self.assertEqual((applied, same, conflicts), (1, 0, [0x200]))

    def test_port_rejects_wrong_track(self):
        original, modified, _ = self.make_images()
        with self.assertRaises(ValueError):
            self.mod.port_epr_diffs(bytes(0x300), original, modified)

    def test_ips_roundtrip(self):
        original, modified, _ = self.make_images()
        patch = self.mod.build_ips(original, modified)
        self.assertEqual(patch[:5], b"PATCH")
        self.assertEqual(patch[-3:], b"EOF")
        self.assertEqual(self.mod.apply_ips(original, patch), modified)


if __name__ == "__main__":
    unittest.main()
