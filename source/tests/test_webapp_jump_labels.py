"""Universal jump/air labels in the webapp ETL table, without SQLAlchemy.

The webapp module imports SQLAlchemy at import time, which is not available in
the plain unit-test environment.  The curated table is a pure literal, so it is
extracted and evaluated directly.
"""
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "webapp" / "kofxi_web" / "etl" / "extractors.py").read_text(encoding="utf-8")
START = SOURCE.index("COMMON_ACTION_LABELS: dict[int, tuple[str, str]] = {")
BRACE = SOURCE.index("{", START)
DEPTH = 0
END = None
for index in range(BRACE, len(SOURCE)):
    if SOURCE[index] == "{":
        DEPTH += 1
    elif SOURCE[index] == "}":
        DEPTH -= 1
        if DEPTH == 0:
            END = index + 1
            break
if END is None:
    raise RuntimeError("unterminated COMMON_ACTION_LABELS")
NS = {}
exec("COMMON_ACTION_LABELS = " + SOURCE[BRACE:END], NS)  # noqa: S102
LABELS = NS["COMMON_ACTION_LABELS"]


class WebappJumpLabelTests(unittest.TestCase):
    def test_every_jump_and_air_action_has_a_label(self):
        for action in list(range(8, 26)) + list(range(100, 148)) + list(range(161, 167)):
            self.assertIn(action, LABELS)

    def test_jump_state_tiers(self):
        expected = {
            8: "Jump startup (neutral)",
            11: "Normal jump (neutral)",
            12: "Normal jump (adelante)",
            13: "Normal jump (atrás)",
            14: "Hop (neutral)",
            17: "Fast hop (neutral)",
            20: "High Jump (neutral)",
            23: "Aterrizaje (neutral)",
            24: "Aterrizaje (adelante)",
            25: "Aterrizaje (atrás)",
        }
        for action, name in expected.items():
            self.assertEqual(LABELS[action][0], name, action)

    def test_air_normal_grid(self):
        expected = {
            100: "Normal jump LP (neutral)",
            104: "Normal jump LK (adelante)",
            111: "Normal jump HK (atrás)",
            112: "Hop LP (neutral)",
            123: "Hop HK (atrás)",
            124: "Fast hop LP (neutral)",
            135: "Fast hop HK (atrás)",
            136: "High Jump LP (neutral)",
            147: "High Jump HK (atrás)",
        }
        for action, name in expected.items():
            self.assertEqual(LABELS[action][0], name, action)

    def test_jump_e_shared_tiers(self):
        self.assertEqual(LABELS[161][0], "Jumping E (Normal/High Jump, neutral)")
        self.assertEqual(LABELS[163][0], "Jumping E (Normal/High Jump, atrás)")
        self.assertEqual(LABELS[164][0], "Jumping E (Hop/Fast hop, neutral)")
        self.assertEqual(LABELS[166][0], "Jumping E (Hop/Fast hop, atrás)")


if __name__ == "__main__":
    unittest.main()
