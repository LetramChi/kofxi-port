import importlib.util
from pathlib import Path
import unittest

SPEC = importlib.util.spec_from_file_location(
    'override_replay', Path(__file__).resolve().parents[1] / 'scripts/compare_uni_override_replay.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class ReplayIdentityTests(unittest.TestCase):
    def identity(self):
        return dict(seed=0, rom_sha256={'rom.dec': 'a' * 64},
                    initial_console_flash_sha256='b' * 64,
                    initial_aw_bios_flash_sha256='c' * 64)

    def test_equal_identity_accepts_seed_zero(self):
        self.assertEqual(MODULE.identity_errors(self.identity(), self.identity()), [])

    def test_every_identity_difference_is_rejected(self):
        for key in self.identity():
            with self.subTest(key=key):
                candidate = self.identity()
                candidate[key] = 1 if key == 'seed' else 'different'
                self.assertEqual(len(MODULE.identity_errors(self.identity(), candidate)), 1)

    def test_missing_identity_is_not_equality(self):
        self.assertEqual(len(MODULE.identity_errors({}, {})), 4)
        candidate = self.identity(); candidate['rom_sha256'] = {}
        self.assertEqual(len(MODULE.identity_errors(self.identity(), candidate)), 1)

    def test_origin_summary_must_be_exact_and_unique(self):
        expected = 'kofxi C a029_079230 origin_a029=12825 expected_pr=8c099368'
        self.assertEqual(MODULE.expected_line_errors(expected + '\n', [expected]), [])
        for text in ('', expected + '0', expected + '\n' + expected):
            self.assertEqual(len(MODULE.expected_line_errors(text, [expected])), 1)


if __name__ == '__main__':
    unittest.main()
