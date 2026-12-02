import importlib.util
import io
import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    'compare_recomp_flycast_ref', ROOT / 'scripts/compare_recomp_flycast_ref.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)

SCENE_PREV = 0x0301
SCENE_CUR = 0x0302
SCENE = (SCENE_PREV << 16) | SCENE_CUR


def state(sel_phase, order_phase):
    return {
        'key': 0,
        'scene': SCENE,
        'scene_prev': SCENE_PREV,
        'scene_cur': SCENE_CUR,
        'scene_counter': 0,
        'clock': 0,
        'sel_phase': sel_phase,
        'order_phase': order_phase,
        'result': {'side_bits': 0, 'rank': 0},
        'gate': None,
        'p1': None,
        'p2': None,
    }


def combat_state(frame, health, point):
    prev, cur = 0x0302, 0x0303
    current = state(1, 1)
    current.update({
        'key': frame,
        'scene': (prev << 16) | cur,
        'scene_prev': prev,
        'scene_cur': cur,
        'p1': {
            'point': point,
            'order': [0],
            'chars': [{'char_id': 1, 'health': health}],
            'human': 1,
            'size': 1,
            'leader': 0,
        },
    })
    return current


class LogicalPhaseComparisonTests(unittest.TestCase):
    def compare(self, recomp, reference, **kwargs):
        return MODULE.compare(recomp, reference, out=io.StringIO(), **kwargs)

    def test_phase_transition_mismatch_is_a_divergence(self):
        for field in ('sel_phase', 'order_phase'):
            with self.subTest(field=field):
                recomp = state(1, 1)
                reference = state(1, 1)
                reference[field] = 2
                self.assertEqual(self.compare([recomp], [reference]), 1)

    def test_repeated_samples_do_not_change_phase_trace(self):
        recomp = [state(1, 1), state(1, 1), state(2, 2)]
        reference = [state(1, 1), state(2, 2), state(2, 2)]
        self.assertEqual(self.compare(recomp, reference), 0)

    def test_missing_phase_observations_fail_closed_except_self_test(self):
        recomp = [state(None, None)]
        reference = [state(None, None)]
        self.assertEqual(self.compare(recomp, reference), 1)
        self.assertEqual(self.compare(recomp, reference,
                                      require_phase_observations=False), 0)

    def test_phase_present_on_only_one_side_is_a_divergence(self):
        self.assertEqual(self.compare([state(1, 1)], [state(None, 1)]), 1)

    def test_cli_fails_on_phase_mismatch_and_missing_phases(self):
        with tempfile.TemporaryDirectory() as directory:
            for recomp_phase, reference_phase, expected in (
                    (1, 2, 'DIVERGE'),
                    (None, None, 'sin observaciones en ambos')):
                recomp = {
                    'kind': 'frame', 'frame': 0, 'scene': SCENE,
                    'result': {'side_bits': 0, 'rank': 0},
                    'sel_phase': recomp_phase, 'order_phase': 1,
                }
                reference = {
                    'kind': 'sample', 'n': 0, 'scene': SCENE,
                    'scene_cur': SCENE_CUR, 'scene_prev': SCENE_PREV,
                    'result': {'side_bits': 0, 'rank': 0},
                    'sel_phase': reference_phase, 'order_phase': 1,
                }
                recomp_path = pathlib.Path(directory) / 'recomp.ndjson'
                reference_path = pathlib.Path(directory) / 'reference.ndjson'
                recomp_path.write_text(json.dumps(recomp) + chr(10))
                reference_path.write_text(json.dumps(reference) + chr(10))
                result = subprocess.run(
                    [sys.executable, str(ROOT / 'scripts/compare_recomp_flycast_ref.py'),
                     str(recomp_path), str(reference_path)],
                    cwd=ROOT, capture_output=True, text=True)
                self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
                self.assertIn(expected, result.stdout)

    def test_ko_slot_sequence_mismatch_is_a_divergence(self):
        recomp = [combat_state(0, 100, 0),
                  combat_state(1, MODULE.KO_HEALTH, 0)]
        reference = [combat_state(0, 100, 0), combat_state(1, 100, 0)]
        output = io.StringIO()
        self.assertEqual(MODULE.compare(recomp, reference, out=output), 1)
        self.assertIn('secuencia de KO DIVERGE', output.getvalue())

    def test_missing_relay_point_sequence_is_a_divergence(self):
        recomp = [combat_state(0, 100, None), combat_state(1, 100, None)]
        reference = [combat_state(0, 100, 0), combat_state(1, 100, 0)]
        self.assertEqual(self.compare(recomp, reference), 1)

    def test_ko_sequence_does_not_compare_unaligned_frame_keys(self):
        recomp = [combat_state(0, 100, 0),
                  combat_state(1, MODULE.KO_HEALTH, 0)]
        reference = [combat_state(10, 100, 0),
                     combat_state(11, MODULE.KO_HEALTH, 0)]
        self.assertEqual(self.compare(recomp, reference), 0)

    def test_cli_fails_on_ko_slot_mismatch(self):
        with tempfile.TemporaryDirectory() as directory:
            recomp_entries = []
            reference_entries = []
            for frame, recomp_health, reference_health in (
                    (0, 100, 100), (1, MODULE.KO_HEALTH, 100)):
                recomp_state = combat_state(frame, recomp_health, 0)
                reference_state = combat_state(frame, reference_health, 0)
                recomp_entries.append({
                    'kind': 'frame', 'frame': frame, 'scene': recomp_state['scene'],
                    'teams': [recomp_state['p1'], None],
                    'result': {'side_bits': 0, 'rank': 0},
                    'sel_phase': 1, 'order_phase': 1,
                })
                reference_entries.append({
                    'kind': 'sample', 'n': frame, 'scene': reference_state['scene'],
                    'scene_cur': reference_state['scene_cur'],
                    'scene_prev': reference_state['scene_prev'],
                    'p1': reference_state['p1'], 'p2': None,
                    'result': {'side_bits': 0, 'rank': 0},
                    'sel_phase': 1, 'order_phase': 1,
                })
            recomp_path = pathlib.Path(directory) / 'recomp.ndjson'
            reference_path = pathlib.Path(directory) / 'reference.ndjson'
            recomp_path.write_text(''.join(json.dumps(row) + chr(10)
                                           for row in recomp_entries))
            reference_path.write_text(''.join(json.dumps(row) + chr(10)
                                              for row in reference_entries))
            result = subprocess.run(
                [sys.executable, str(ROOT / 'scripts/compare_recomp_flycast_ref.py'),
                 str(recomp_path), str(reference_path)],
                cwd=ROOT, capture_output=True, text=True)
            self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
            self.assertIn('secuencia de KO DIVERGE', result.stdout)


if __name__ == '__main__':
    unittest.main()
