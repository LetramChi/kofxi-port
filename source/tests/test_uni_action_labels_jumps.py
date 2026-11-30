import importlib.util
import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
SPEC = importlib.util.spec_from_file_location("uni_editor_labels", ROOT / "src" / "uni_editor.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
LABELS = MODULE.COMMON_ACTION_LABELS


class JumpActionLabelTests(unittest.TestCase):
    def test_jump_state_tiers(self):
        expected = {
            8: "jump startup (N)", 9: "jump startup (F)", 10: "jump startup (B)",
            11: "jump normal (N)", 12: "jump normal (F)", 13: "jump normal (B)",
            14: "jump small (N)", 15: "jump small (F)", 16: "jump small (B)",
            17: "jump hyper (N)", 18: "jump hyper (F)", 19: "jump hyper (B)",
            20: "jump super (N)", 21: "jump super (F)", 22: "jump super (B)",
            23: "landing (N)", 24: "landing (F)", 25: "landing (B)",
        }
        for action, label in expected.items():
            self.assertEqual(LABELS.get(action), label, action)

    def test_every_air_normal_has_a_label(self):
        for action in range(100, 148):
            self.assertIn(action, LABELS)
            self.assertRegex(LABELS[action], r"^(j|sj|lj|hj)\.[A-D] \((N|F|B)\)$")

    def test_air_normal_tiers(self):
        self.assertEqual(LABELS[100], "j.A (N)")
        self.assertEqual(LABELS[112], "sj.A (N)")
        self.assertEqual(LABELS[124], "lj.A (N)")
        self.assertEqual(LABELS[136], "hj.A (N)")
        self.assertEqual(LABELS[147], "hj.D (B)")

    def test_jump_e_shared_tiers(self):
        self.assertEqual(LABELS[161], "j.E (normal/super N)")
        self.assertEqual(LABELS[163], "j.E (normal/super B)")
        self.assertEqual(LABELS[164], "j.E (hop/hyper N)")
        self.assertEqual(LABELS[166], "j.E (hop/hyper B)")
        for action in range(161, 167):
            self.assertIn(action, LABELS)


if __name__ == "__main__":
    unittest.main()
