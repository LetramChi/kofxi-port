import importlib.util
from pathlib import Path
from types import SimpleNamespace
import unittest

SPEC = importlib.util.spec_from_file_location('event_scan', Path(__file__).resolve().parents[1] /
                                             'scripts/kofxi/summarize_event_dispatch_scan.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class EventScanTests(unittest.TestCase):
    def parse(self, text):
        path = SimpleNamespace(read_bytes=lambda: text.encode(), as_posix=lambda: 'scan.txt')
        return MODULE.parse_scan(path)

    def probe(self, outcome='success', faults=0):
        return (f'PROBE descriptor=00000100 outcome={outcome} r0=0000000e pc=8c0a35ee '
                f'instructions=3151 frame_bytes=216 writes=393 outside_stack=284 faults={faults} '
                'first_fault=00000000 device_accesses=4 indirect=00000000 context_after=8c197594 '
                'callees=8c01ce54,8c079918,\n')

    def summary(self):
        return 'SCAN probes=1 success=1 rejected=0 limited=0 faulted=0\n'

    def test_retains_observations_not_acceptance(self):
        result = self.parse(self.probe() + self.summary())
        self.assertEqual(result['probes'][0]['callees'], ['0x8c01ce54', '0x8c079918'])
        self.assertEqual(result['by_type']['1']['success'], 1)
        self.assertNotIn('passed', result)

    def test_missing_wrong_summary_and_duplicates(self):
        for text in (self.probe(), self.probe() + self.summary().replace('probes=1', 'probes=2'),
                     self.probe() + self.summary().replace('success=1', 'success=0'),
                     self.probe()*2 + 'SCAN probes=2 success=2 rejected=0 limited=0 faulted=0\n'):
            with self.assertRaises(ValueError):
                self.parse(text)

    def test_clean_return_cannot_hide_fault(self):
        with self.assertRaises(ValueError):
            self.parse(self.probe(faults=1) + self.summary())


if __name__ == '__main__':
    unittest.main()
