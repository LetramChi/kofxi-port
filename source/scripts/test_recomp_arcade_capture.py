#!/usr/bin/env python3
"""Focused tests for Arcade input-log validation before replay."""
import importlib.util
from pathlib import Path
import tempfile
import unittest

SCRIPT = Path(__file__).with_name('run_recomp_arcade.py')
SPEC = importlib.util.spec_from_file_location('run_recomp_arcade', SCRIPT)
arcade = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(arcade)


class InputLogTests(unittest.TestCase):
    def check(self, text, expected=None, error=None):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / 'inputs.csv'
            path.write_text(text, encoding='ascii')
            if error:
                with self.assertRaisesRegex(ValueError, error):
                    arcade.input_count(path)
            else:
                self.assertEqual(arcade.input_count(path), expected)

    def test_contiguous_full_controller_rows(self):
        self.check('# inputs\n0,0,0,0,128,128,128,128,0\n1,4,0,0,0,128,128,128,32\n', 2)

    def test_gap_is_rejected(self):
        self.check('0,0,0,0,128,128,128,128,0\n2,0,0,0,128,128,128,128,0\n', error='Frames/mandos')

    def test_bad_axis_range_is_rejected(self):
        self.check('0,0,0,0,256,128,128,128,0\n', error='Frames/mandos')

    def test_old_or_truncated_format_is_rejected(self):
        self.check('0,0,0\n', error='Input inválido')


class ReplayEnvironmentTests(unittest.TestCase):
    def test_replay_hash_output_is_redirected_away_from_source_capture(self):
        with tempfile.TemporaryDirectory() as temp:
            output = Path(temp) / 'replay'
            output.mkdir()
            source_hash = Path(temp) / 'source' / 'state-hash.txt'
            env = {'KOFXI_STATE_HASH': 'ambient-path', 'KOFXI_CHEATS': 'other'}
            recorded = {
                'KOFXI_STATE_HASH': str(source_hash),
                'KOFXI_STATE_HASH_EVERY': '1',
                'KOFXI_STATE_HASH_FROM': '0',
                'KOFXI_CHEATS': 'time10,cpustop',
            }

            actual = arcade.replay_instrumentation_environment(env, recorded, output)

            self.assertEqual(actual['KOFXI_STATE_HASH'], str(output / 'state-hash.txt'))
            self.assertEqual(actual['KOFXI_STATE_HASH_EVERY'], '1')
            self.assertEqual(actual['KOFXI_STATE_HASH_FROM'], '0')
            self.assertEqual(actual['KOFXI_CHEATS'], 'time10,cpustop')
            self.assertEqual(recorded['KOFXI_STATE_HASH'], str(source_hash))


class CreditEventTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)

    def binary(self, payload):
        path = self.directory / 'kofxi_boot'
        path.write_bytes(payload)
        return path

    def events(self, text):
        path = self.directory / 'events.ndjson'
        path.write_text(text, encoding='utf-8')
        return path

    def test_binary_with_credit_format_string_is_accepted(self):
        self.assertTrue(arcade.binary_emits_credit_events(
            self.binary(b'\0' * 64 + arcade.CREDIT_EVENT_MARKER + b'%u')))

    def test_marker_split_across_read_chunks_is_found(self):
        marker = arcade.CREDIT_EVENT_MARKER
        payload = b'x' * ((1 << 20) - 5) + marker + b'y' * 16
        self.assertTrue(arcade.binary_emits_credit_events(self.binary(payload)))

    def test_old_binary_is_rejected(self):
        self.assertFalse(arcade.binary_emits_credit_events(
            self.binary(b'"result":{"side_bits":%u}' * 100)))

    def test_events_with_credit_source_on_every_frame(self):
        self.assertTrue(arcade.events_have_credit_fields(self.events(
            '{"kind":"header"}\n'
            '{"kind":"frame","frame":0,"credits":{"source":[0,0,0]}}\n'
            '{"kind":"frame","frame":1,"credits":{"source":[1,1,1]}}\n')))

    def test_one_frame_without_credits_fails(self):
        self.assertFalse(arcade.events_have_credit_fields(self.events(
            '{"kind":"frame","frame":0,"credits":{"source":[0,0,0]}}\n'
            '{"kind":"frame","frame":1}\n')))

    def test_no_frames_fails(self):
        self.assertFalse(arcade.events_have_credit_fields(self.events('{"kind":"header"}\n')))


if __name__ == '__main__':
    unittest.main()
