#!/usr/bin/env python3
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

SCRIPT = Path(__file__).with_name('check_arcade_expected.py')
SPEC = importlib.util.spec_from_file_location('check_arcade_expected', SCRIPT)
gate = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(gate)


def expected_fixture():
    return {
        'schema_version': 1,
        'scene_chain': [{'frame': 0, 'scene': '0x00000000'},
                        {'frame': 2, 'scene': '0x00000007'}],
        'anchors': [
            {'name': 'credit_accepted', 'status': 'not_observed',
             'reason': 'not encoded'},
            {'name': 'selection_roster_visible', 'status': 'observed', 'frame': 1,
             'checks': [{'path': 'teams.0.chars.0.char_id', 'equals': 15}]},
            {'name': 'order_complete', 'status': 'not_observed', 'reason': 'not encoded'},
            {'name': 'actors_created', 'status': 'not_observed', 'reason': 'not encoded'},
            {'name': 'control_enabled', 'status': 'not_observed', 'reason': 'not encoded'},
            {'name': 'ko_events', 'status': 'not_observed', 'reason': 'capture ends before KO'},
            {'name': 'result', 'status': 'not_observed', 'reason': 'capture ends before result'}
        ],
        'state_hashes': [{'frame': 0, 'hashes': {
            'ram': 'a', 'vram': 'b', 'cpu': 'c', 'aram': 'd'}}]
    }


class ReplayGateTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.expected = expected_fixture()
        (self.directory / 'events.ndjson').write_text(
            '{"kind":"header"}\n'
            '{"kind":"frame","frame":0,"scene":0,"teams":[{"chars":[{"char_id":0}]}]}\n'
            '{"kind":"frame","frame":1,"scene":0,"teams":[{"chars":[{"char_id":15}]}]}\n'
            '{"kind":"frame","frame":2,"scene":7,"teams":[{"chars":[{"char_id":15}]}]}\n')
        (self.directory / 'state-hash.txt').write_text(
            '# frame ram vram cpu aram\n0 a b c d\n')

    def verify(self, expected=None, **kwargs):
        return gate.verify(expected or self.expected, self.directory, **kwargs)

    def test_matches_observed_scope_and_reports_limited_anchors(self):
        result = self.verify()
        self.assertEqual(result['frames'], 3)
        self.assertEqual(result['observed_anchors'], 1)
        self.assertEqual(result['unobserved_anchors'], 6)

    def test_missing_anchor_frame_fails_closed(self):
        self.expected['anchors'][1]['frame'] = 99
        with self.assertRaisesRegex(ValueError, 'required anchor frame'):
            self.verify()

    def test_full_scope_rejects_declared_unobserved_anchor(self):
        with self.assertRaisesRegex(ValueError, 'explicitly not observed'):
            self.verify(require_complete_anchors=True)

    def test_scene_chain_difference_fails(self):
        self.expected['scene_chain'][1]['frame'] = 1
        with self.assertRaisesRegex(ValueError, 'scene chain mismatch'):
            self.verify()

    def test_hash_difference_fails(self):
        self.expected['state_hashes'][0]['hashes']['ram'] = 'wrong'
        with self.assertRaisesRegex(ValueError, 'state hash mismatch'):
            self.verify()

    def test_missing_hash_sample_fails(self):
        self.expected['state_hashes'][0]['frame'] = 600
        with self.assertRaisesRegex(ValueError, 'state hash sample'):
            self.verify()

    def test_missing_unobserved_reason_fails(self):
        self.expected['anchors'][0].pop('reason')
        with self.assertRaisesRegex(ValueError, 'needs a reason'):
            self.verify()

    def test_missing_required_anchor_fails_closed(self):
        self.expected['anchors'] = self.expected['anchors'][1:]
        with self.assertRaisesRegex(ValueError, 'anchor inventory mismatch'):
            self.verify()


def credit_frame(frame, source, scene=0):
    return {'kind': 'frame', 'frame': frame, 'scene': scene,
            'teams': [{'chars': [{'char_id': 15}]}],
            'credits': {'p1': source[0], 'p2': source[1], 'slot3': 0x0300 | source[2],
                        'source': list(source)}}


class CreditAnchorTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.frames = [credit_frame(0, [0, 0, 0]), credit_frame(1, [0, 0, 0]),
                       credit_frame(2, [1, 1, 1], scene=7)]
        self.write(self.frames)
        (self.directory / 'state-hash.txt').write_text(
            '# frame ram vram cpu aram\n0 a b c d\n')
        self.expected = expected_fixture()
        self.expected['anchors'][0] = {
            'name': 'credit_accepted', 'status': 'observed', 'frame': 2,
            'checks': [{'path': 'credits.source.0', 'equals': 1, 'previous_equals': 0}]}

    def write(self, frames):
        (self.directory / 'events.ndjson').write_text(
            '{"kind":"header"}\n' + ''.join(json.dumps(row) + '\n' for row in frames))

    def test_credit_edge_anchor_passes(self):
        result = gate.verify(self.expected, self.directory)
        self.assertEqual(result['observed_anchors'], 2)

    def test_credit_level_without_edge_fails(self):
        # Value already 1 on the previous frame: a level, not an acceptance.
        self.frames[1] = credit_frame(1, [1, 1, 1])
        self.write(self.frames)
        with self.assertRaisesRegex(ValueError, 'before the anchor'):
            gate.verify(self.expected, self.directory)

    def test_previous_frame_missing_fails_closed(self):
        self.expected['anchors'][0]['frame'] = 0
        self.expected['anchors'][0]['checks'][0]['equals'] = 0
        with self.assertRaisesRegex(ValueError, 'previous frame -1'):
            gate.verify(self.expected, self.directory)

    def test_capture_without_credit_field_fails_closed(self):
        for row in self.frames:
            row.pop('credits')
        self.write(self.frames)
        with self.assertRaisesRegex(ValueError, 'missing anchor field'):
            gate.verify(self.expected, self.directory)

    def test_derive_first_increase_from_source_counters(self):
        anchor = gate.derive_credit_anchor(self.frames)
        self.assertEqual(anchor['frame'], 2)
        self.assertEqual(anchor['checks'],
                         [{'path': 'credits.source.0', 'equals': 1, 'previous_equals': 0}])

    def test_derive_uses_p2_source_when_only_p2_rises(self):
        frames = [credit_frame(0, [0, 0, 0]), credit_frame(1, [0, 2, 0])]
        anchor = gate.derive_credit_anchor(frames)
        self.assertEqual(anchor['checks'][0]['path'], 'credits.source.1')

    def test_derive_ignores_credit_consumption(self):
        frames = [credit_frame(0, [1, 1, 1]), credit_frame(1, [0, 0, 0])]
        self.assertIsNone(gate.derive_credit_anchor(frames))

    def test_derive_rejects_capture_without_credit_field(self):
        frames = [{'kind': 'frame', 'frame': 0, 'scene': 0}]
        with self.assertRaisesRegex(ValueError, 'predates credit events'):
            gate.derive_credit_anchor(frames)

    def test_derived_anchor_round_trips_through_gate(self):
        self.expected['anchors'][0] = gate.derive_credit_anchor(self.frames)
        self.assertEqual(gate.verify(self.expected, self.directory)['observed_anchors'], 2)

    def test_cli_prints_anchor(self):
        self.assertEqual(gate.main(['--run', str(self.directory), '--print-credit-anchor']), 0)

    def test_cli_fails_on_legacy_capture(self):
        self.write([{'kind': 'frame', 'frame': 0, 'scene': 0}])
        self.assertEqual(gate.main(['--run', str(self.directory), '--print-credit-anchor']), 1)


if __name__ == '__main__':
    unittest.main()
