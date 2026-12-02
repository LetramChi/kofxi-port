import importlib.util
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    'compare_state_hash', ROOT / 'scripts/compare_state_hash.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def h(value):
    return f'{value:016x}'


def write(text):
    handle = tempfile.NamedTemporaryFile('w', suffix='.csv', delete=False)
    handle.write(text)
    handle.close()
    return pathlib.Path(handle.name)


class CompareStateHashTests(unittest.TestCase):
    def test_equal_logs(self):
        left = write(f'# frame ram vram cpu\n0 {h(0xaa)} {h(0xbb)} {h(0xcc)}\n'
                     f'60 {h(0xdd)} {h(0xee)} {h(0xff)}\n')
        right = write(f'# frame ram vram cpu\n0 {h(0xaa)} {h(0xbb)} {h(0xcc)}\n'
                      f'60 {h(0xdd)} {h(0xee)} {h(0xff)}\n')
        result = MODULE.compare(MODULE.load(left), MODULE.load(right))
        self.assertTrue(result['equal'])
        self.assertEqual(result['shared'], 2)
        self.assertTrue(all(item['differing'] == 0
                            for item in result['components'].values()))

    def test_hash_hexadecimal_case_is_ignored(self):
        left = write(f'# frame ram vram cpu\n0 {h(0xaa).upper()} {h(0xbb).upper()} {h(0xcc).upper()}\n')
        right = write(f'# frame ram vram cpu\n0 {h(0xaa)} {h(0xbb)} {h(0xcc)}\n')
        self.assertTrue(MODULE.compare(MODULE.load(left), MODULE.load(right))['equal'])

    def test_first_divergence_per_component(self):
        left = write(f'0 {h(0xaa)} {h(0xbb)} {h(0xcc)}\n'
                     f'60 {h(0xdd)} {h(0xee)} {h(0xff)}\n'
                     f'120 {h(0x11)} {h(0x22)} {h(0x33)}\n')
        right = write(f'0 {h(0xaa)} {h(0xbb)} {h(0xcc)}\n'
                      f'60 {h(0xdd)} {h(0xee)} {h(0)}\n'
                      f'120 {h(0x11)} {h(0x99)} {h(0x33)}\n')
        result = MODULE.compare(MODULE.load(left), MODULE.load(right))
        self.assertFalse(result['equal'])
        self.assertEqual(result['components']['ram']['first'], None)
        self.assertEqual(result['components']['vram']['first'], 120)
        self.assertEqual(result['components']['cpu']['first'], 60)
        self.assertEqual(result['components']['vram']['differing'], 1)

    def test_audio_column_is_compared(self):
        left = write(f'# frame ram vram cpu aram\n0 {h(0xaa)} {h(0xbb)} {h(0xcc)} {h(0xdd)}\n'
                     f'60 {h(0xee)} {h(0xff)} {h(0)} {h(0x11)}\n')
        right = write(f'# frame ram vram cpu aram\n0 {h(0xaa)} {h(0xbb)} {h(0xcc)} {h(0xdd)}\n'
                      f'60 {h(0xee)} {h(0xff)} {h(0)} {h(0x22)}\n')
        result = MODULE.compare(MODULE.load(left), MODULE.load(right))
        self.assertFalse(result['equal'])
        self.assertEqual(result['components']['aram']['first'], 60)
        self.assertEqual(result['components']['cpu']['differing'], 0)

    def test_missing_component_is_not_equal(self):
        left = write(f'# frame ram vram cpu\n0 {h(0xaa)} {h(0xbb)} {h(0xcc)}\n')
        right = write(f'# frame ram vram cpu aram\n0 {h(0xaa)} {h(0xbb)} {h(0xcc)} {h(0xdd)}\n')
        result = MODULE.compare(MODULE.load(left), MODULE.load(right))
        self.assertFalse(result['equal'])
        self.assertEqual(result['components']['aram']['missing_left'], 1)
        self.assertEqual(result['components']['aram']['missing_right'], 0)

    def test_selected_ram_component_compares_ram_only_reference(self):
        recomp = write(f'# frame ram vram cpu aram\n0 {h(1)} {h(2)} {h(3)} {h(4)}\n'
                       f'60 {h(5)} {h(6)} {h(7)} {h(8)}\n')
        flycast = write(f'# frame ram\n0 {h(1)}\n60 {h(5)}\n')
        result = MODULE.compare(MODULE.load(recomp), MODULE.load(flycast),
                                components=['ram'])
        self.assertTrue(result['equal'])
        self.assertEqual(result['names'], ['ram'])

    def test_cli_accepts_ram_component_before_paths(self):
        recomp = write(f'# frame ram vram cpu aram\n0 {h(1)} {h(2)} {h(3)} {h(4)}\n')
        flycast = write(f'# frame ram\n0 {h(1)}\n')
        result = subprocess.run([
            sys.executable, str(ROOT / 'scripts/compare_state_hash.py'),
            '--components', 'ram', str(recomp), str(flycast),
        ], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_selected_ram_component_reports_divergence(self):
        recomp = write(f'# frame ram vram cpu aram\n0 {h(1)} {h(2)} {h(3)} {h(4)}\n'
                       f'60 {h(5)} {h(6)} {h(7)} {h(8)}\n')
        flycast = write(f'# frame ram\n0 {h(1)}\n60 {h(9)}\n')
        result = MODULE.compare(MODULE.load(recomp), MODULE.load(flycast),
                                components=['ram'])
        self.assertFalse(result['equal'])
        self.assertEqual(result['components']['ram']['first'], 60)

    def test_selected_missing_component_fails_closed(self):
        left = write(f'# frame ram\n0 {h(1)}\n')
        right = write(f'# frame vram\n0 {h(1)}\n')
        with self.assertRaisesRegex(ValueError, 'not present in both'):
            MODULE.compare(MODULE.load(left), MODULE.load(right),
                           components=['ram'])

    def test_min_shared_is_enforced(self):
        left = write(f'0 {h(1)} {h(2)} {h(3)}\n')
        right = write(f'0 {h(1)} {h(2)} {h(3)}\n')
        self.assertTrue(MODULE.compare(MODULE.load(left), MODULE.load(right))['equal'])
        self.assertFalse(MODULE.compare(MODULE.load(left), MODULE.load(right),
                                        min_shared=2)['equal'])

    def test_compare_api_rejects_zero_minimum(self):
        empty = (list(MODULE.DEFAULT_NAMES), {})
        with self.assertRaisesRegex(ValueError, 'min_shared must be >= 1'):
            MODULE.compare(empty, empty, min_shared=0)

    def test_duplicate_frames_are_rejected(self):
        path = write(f'0 {h(1)} {h(2)} {h(3)}\n0 {h(1)} {h(2)} {h(3)}\n')
        with self.assertRaises(ValueError):
            MODULE.load(path)

    def test_missing_frames_are_reported(self):
        left = write(f'0 {h(1)} {h(2)} {h(3)}\n60 {h(4)} {h(5)} {h(6)}\n')
        right = write(f'0 {h(1)} {h(2)} {h(3)}\n120 {h(4)} {h(5)} {h(6)}\n')
        result = MODULE.compare(MODULE.load(left), MODULE.load(right))
        self.assertEqual(result['only_left'], [60])
        self.assertEqual(result['only_right'], [120])
        self.assertFalse(result['equal'])

    def test_empty_component_header_is_rejected(self):
        path = write('# frame\n0\n')
        with self.assertRaisesRegex(ValueError, 'at least one component'):
            MODULE.load(path)

    def test_duplicate_component_header_is_rejected(self):
        path = write(f'# frame ram ram\n0 {h(1)} {h(2)}\n')
        with self.assertRaisesRegex(ValueError, 'duplicate component names'):
            MODULE.load(path)

    def test_component_header_cannot_change_after_samples(self):
        path = write(f'# frame ram vram cpu\n0 {h(1)} {h(2)} {h(3)}\n'
                     f'# frame ram\n60 {h(4)}\n')
        with self.assertRaisesRegex(ValueError, 'component header changed after samples'):
            MODULE.load(path)

    def test_negative_frame_is_rejected(self):
        path = write(f'# frame ram vram cpu\n-1 {h(1)} {h(2)} {h(3)}\n')
        with self.assertRaisesRegex(ValueError, 'frame must be nonnegative'):
            MODULE.load(path)

    def test_invalid_line_is_an_error(self):
        path = write('0 aa bb\n')
        with self.assertRaises(ValueError):
            MODULE.load(path)


if __name__ == '__main__':
    unittest.main()
