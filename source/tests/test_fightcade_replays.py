import importlib.util
import json
from pathlib import Path
import socket
import struct
import tempfile
import threading
import unittest
from unittest import mock


SPEC = importlib.util.spec_from_file_location(
    'fightcade_replays', Path(__file__).resolve().parents[1] / 'scripts/fightcade_replays.py')


def text(value):
    raw = value.encode() + b'\0'
    return struct.pack('<I', len(raw)) + raw


def message(command, body, sequence=1):
    return struct.pack('<III', len(body), sequence, command) + body


QUARK = '1793804014826-6269'


def replay(ids=(0, 1, 2), quark=QUARK):
    header = struct.pack('<I', 3) + b''.join(text(v) for v in
        ('kofxi', 'Player', 'Player', quark, '')) + struct.pack('<I', 0) + text('') + text('')
    records = b''.join(struct.pack('<6I', frame, 4, 8, 0, 0, 0) for frame in ids)
    return message(5, text('one#0,0,XX') + text('two#0,0,XX')) + message(3, header) + message(
        6, struct.pack('<I', 24) + records)


class FightcadeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.mod = importlib.util.module_from_spec(SPEC)
        SPEC.loader.exec_module(cls.mod)

    def test_target_and_request(self):
        target = self.mod.parse_target('https://replay.fightcade.com/flycast/flycast_kofxi/' + QUARK)
        self.assertEqual(target, QUARK)
        self.assertEqual(self.mod.parse_redirect('fcade://stream/flycast/flycast_kofxi/' + QUARK + '.2,7007', QUARK), '2')
        request = self.mod.spectate_request(QUARK, '2')
        body = text(QUARK) + text('2') + text('kofxi')
        self.assertEqual(request, message(4, body))

    def test_untrusted_targets(self):
        for value in ('../../save', 'https://evil.test/' + QUARK,
                      'https://replay.fightcade.com/fbneo/kofxi/' + QUARK,
                      'https://replay.fightcade.com/flycast/flycast_kofxi/' + QUARK + '?x=1'):
            with self.subTest(value=value), self.assertRaises(ValueError):
                self.mod.parse_target(value)
        for suffix in ('.2,7100', '.2,7007/../x'):
            with self.assertRaises(ValueError):
                self.mod.parse_redirect('fcade://stream/flycast/flycast_kofxi/' + QUARK + suffix, QUARK)

    def test_valid_stream(self):
        result = self.mod.validate_stream(replay(), QUARK)
        self.assertEqual(result['frame_count'], 3)
        self.assertEqual(result['players'], ['one#0,0,XX', 'two#0,0,XX'])
        self.assertFalse(result['playback_complete'])

    def test_dojo_first_input_buffer_can_have_sequence_zero(self):
        data = bytearray(replay())
        offset = 0
        while offset < len(data):
            size, sequence, command = struct.unpack_from('<III', data, offset)
            if command == 6:
                struct.pack_into('<I', data, offset + 4, 0)
                break
            offset += 12 + size
        self.assertEqual(self.mod.validate_stream(bytes(data), QUARK)['frame_count'], 3)

    def test_invalid_streams_fail_closed(self):
        bad = [replay()[:-1], replay((0, 2)), replay((0, 1, 1)), replay((), QUARK),
               replay(quark='1793804014826-0000'), replay() + message(999, b''),
               struct.pack('<III', 0xffffffff, 1, 3)]
        for data in bad:
            with self.subTest(data=data[-24:]), self.assertRaises(ValueError):
                self.mod.validate_stream(data, QUARK)

    def test_capture_eof_and_truncation(self):
        for data, limit, success in ((replay(), 10000, True), (replay(), 10, False), (replay()[:-1], 10000, False)):
            with tempfile.TemporaryDirectory() as directory:
                server, client = socket.socketpair()
                def send():
                    with server:
                        try:
                            server.sendall(data)
                            server.shutdown(socket.SHUT_WR)
                        except OSError:
                            pass
                thread = threading.Thread(target=send)
                thread.start()
                with client:
                    if success:
                        result = self.mod.capture_socket(client, Path(directory) / 'replay.flyr', QUARK, max_bytes=limit, timeout=1)
                        self.assertEqual(result['termination'], 'EOF')
                    else:
                        with self.assertRaises(ValueError):
                            self.mod.capture_socket(client, Path(directory) / 'replay.flyr', QUARK, max_bytes=limit, timeout=1)
                thread.join(2)

    def test_capture_timeout_is_not_success(self):
        with tempfile.TemporaryDirectory() as directory:
            server, client = socket.socketpair()
            with server, client, self.assertRaises(ValueError):
                self.mod.capture_socket(client, Path(directory) / 'replay.flyr', QUARK, timeout=0.02)

    def test_sampling_is_frozen_and_does_not_invent(self):
        rows = [{'quark': '1793804014826-' + str(i), 'duration': 200} for i in range(7)]
        rows += [rows[0], {'quark': '1793804014826-99', 'duration': 900}]
        a = self.mod.select_sample(rows, 5, 17, 300)
        self.assertEqual(a, self.mod.select_sample(rows, 5, 17, 300))
        self.assertEqual(len(a['selected']), 5)
        self.assertEqual(len(a['excluded']), 2)
        short = self.mod.select_sample(rows[:2], 5, 17, 300)
        self.assertEqual(short['status'], 'INSUFFICIENT')

    def trace(self):
        identity = {key: 'a' * 64 for key in self.mod.IDENTITY_KEYS}
        header = {'kind': 'identity', 'identity': identity,
                  'domain': 'synthetic-v1', 'fields': ['scene', 'health'],
                  'anchor': 'before-input-poll', 'initial_state_verified': True,
                  'input_alignment_verified': True, 'expected_frames': 2}
        return [header,
                {'kind': 'frame', 'frame': 0, 'inputs': [0, 0], 'state': {'scene': 1, 'health': [100, 100]}},
                {'kind': 'frame', 'frame': 1, 'inputs': [4, 0], 'state': {'scene': 1, 'health': [100, 90]}},
                {'kind': 'end', 'last_frame': 1, 'frames': 2, 'complete': True}]

    def test_compare_requires_preconditions_and_complete_sequences(self):
        trace = self.trace()
        self.assertEqual(self.mod.compare_traces(trace, trace)['status'], 'PASS')
        for mutation in ('identity', 'initial', 'field', 'frame', 'end', 'input'):
            candidate = json.loads(json.dumps(trace))
            if mutation == 'identity':
                candidate[0]['identity'].pop(self.mod.IDENTITY_KEYS[0])
            elif mutation == 'initial':
                candidate[0]['initial_state_verified'] = False
            elif mutation == 'field':
                del candidate[2]['state']['health']
            elif mutation == 'frame':
                candidate.pop(1)
            elif mutation == 'input':
                candidate[2]['inputs'] = [5, 0]
            else:
                candidate.pop()
            with self.subTest(mutation=mutation):
                self.assertNotEqual(self.mod.compare_traces(trace, candidate)['status'], 'PASS')

    def test_compare_reports_first_difference(self):
        a, b = self.trace(), self.trace()
        b[2]['state']['health'] = [100, 80]
        result = self.mod.compare_traces(a, b)
        self.assertEqual(result['status'], 'DIVERGED')
        self.assertEqual(result['first_difference']['frame'], 1)

    def test_compare_rejects_malformed_rows_and_type_coercion(self):
        for value in ([None, {}, {}], [[], {}, {}], [{'kind': 'identity', 'identity': []}, {}, {}]):
            self.assertEqual(self.mod.compare_traces(self.trace(), value)['status'], 'BLOCKED')
        left, right = self.trace(), self.trace()
        right[1]['state']['scene'] = True
        self.assertEqual(self.mod.compare_traces(left, right)['status'], 'DIVERGED')

    def test_pinned_case_is_included_and_missing_pin_is_not_invented(self):
        rows = [{'quark': '1793804014826-' + str(i), 'duration': 200} for i in range(8)]
        pin = rows[0]['quark']
        sample = self.mod.select_sample(rows, 5, 17, 300, include=[pin])
        self.assertEqual(sample['selected'][0]['quark'], pin)
        missing = self.mod.select_sample(rows, 5, 17, 300, include=[QUARK])
        self.assertEqual(missing['status'], 'INSUFFICIENT')
        self.assertIn(QUARK, missing['missing_includes'])

    def test_partial_is_preserved_and_destination_never_overwritten(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'capture.flyr'
            path.write_bytes(b'user evidence')
            left, right = socket.socketpair()
            with left, right, self.assertRaises(ValueError):
                self.mod.capture_socket(left, path, QUARK, timeout=0.01)
            self.assertEqual(path.read_bytes(), b'user evidence')

    def test_workspace_refuses_nonempty_unknown_and_symlinks(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'unknown').write_text('user file')
            with self.assertRaises(ValueError):
                self.mod.workspace(root)
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / 'managed'
            self.mod.workspace(root)
            (root / 'escape').symlink_to(Path(directory), target_is_directory=True)
            with self.assertRaises(ValueError):
                self.mod.workspace_size(root)

    def test_budget_includes_existing_files(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / 'managed'
            self.mod.workspace(root)
            (root / 'file').write_bytes(b'x' * 100)
            with self.assertRaises(ValueError):
                self.mod.ensure_budget(root, 100, 100)

    def prepared(self, directory):
        root = self.mod.workspace(Path(directory) / 'managed')
        cache = root / 'replays' / QUARK
        cache.mkdir(parents=True)
        (cache / 'replay.flyr').write_bytes(replay())
        metadata = self.mod.validate_stream(replay(), QUARK)
        metadata['termination'] = 'EOF'
        self.mod.write_json(cache / 'download.json', metadata)
        sources = []
        for name in ('rom', 'bios', 'state'):
            source = Path(directory) / name
            source.write_bytes(name.encode())
            sources.append(source)
        binary = Path(directory) / 'fake dojo'
        binary.write_text('''#!/usr/bin/env python3
import os, pathlib, re, socket, struct
p = pathlib.Path(os.environ['DOJO_BASE_DIR'])
config = (p / 'emu.cfg').read_text()
port = int(re.search(r'SpectatorPort = (\\d+)', config)[1])
quark = re.search(r'Quark = (\\S+)', config)[1]
def text(s):
    b = s.encode() + b'\\0'
    return struct.pack('<I', len(b)) + b
b = text(quark) + text('2') + text('kofxi')
with socket.create_connection(('127.0.0.1', port), timeout=2) as c:
    c.sendall(struct.pack('<III', len(b), 1, 4) + b)
    while c.recv(65536):
        pass
print('fake process: not a guest capture')
''')
        binary.chmod(0o755)
        with mock.patch.object(self.mod, 'verify_original_rom'):
            session = self.mod.prepare(root, QUARK, binary, *sources,
                'a' * 40, 'test', 512 * 1024 * 1024, '6.53')
        return root, root / session['profile'] / 'session.json', session

    def test_prepare_is_isolated_and_does_not_launch(self):
        with tempfile.TemporaryDirectory() as directory:
            root, path, session = self.prepared(directory)
            self.assertTrue(path.is_file())
            profile = root / session['profile']
            self.assertFalse((profile / 'stdout.log').exists())
            self.assertTrue((profile / 'data/commits').exists())
            self.assertTrue((profile / 'data/kofxi.state.net').exists())
            self.assertEqual((Path(directory) / 'state').read_bytes(), b'state')

    def test_fake_runtime_exit_and_transport_are_not_playback_pass(self):
        with tempfile.TemporaryDirectory() as directory:
            root, path, session = self.prepared(directory)
            with mock.patch.object(self.mod.sys, 'platform', 'darwin'):
                result = self.mod.run_session(root, path, 3, 512 * 1024 * 1024)
            self.assertEqual(result['returncode'], 0)
            self.assertTrue(result['transport']['transport_complete'])
            self.assertEqual(result['status'], 'INCOMPLETE')
            self.assertFalse(result['playback_complete'])

    def test_resource_mutation_prevents_launch(self):
        with tempfile.TemporaryDirectory() as directory:
            root, path, session = self.prepared(directory)
            (root / session['profile'] / 'ROMs/kofxi.zip').write_bytes(b'changed')
            with mock.patch.object(self.mod.sys, 'platform', 'darwin'), self.assertRaises(ValueError):
                self.mod.run_session(root, path, 1, 512 * 1024 * 1024)

    def test_unsupported_runtime_platform_is_explicit(self):
        with tempfile.TemporaryDirectory() as directory:
            root, path, session = self.prepared(directory)
            with mock.patch.object(self.mod.sys, 'platform', 'unsupported'), self.assertRaisesRegex(ValueError, 'UNSUPPORTED'):
                self.mod.run_session(root, path, 1, 512 * 1024 * 1024)


if __name__ == '__main__':
    unittest.main()
