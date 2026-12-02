"""Synthetic parser regression: historical logs and new FPU fields."""
from pathlib import Path
import tempfile
import unittest
from scripts.kofxi.summarize_event_dispatch_scan import parse_scan


class EventScanTests(unittest.TestCase):
    def parse(self, extra='', outcome='success', summary='success=1 rejected=0 limited=0 faulted=0', error=''):
        text = (f'PROBE descriptor=00100100 outcome={outcome} r0=00000000 pc=8c0a35ee '
                f'instructions=100 frame_bytes=156 writes=2 outside_stack=0 faults=0 '
                f'first_fault=00000000 device_accesses=0 indirect=00000000 context_after=8c197594 '
                f'{extra}callees=8c0a0a84,{error}\nSCAN probes=1 {summary}\n')
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'scan.txt'
            path.write_text(text, encoding='utf-8-sig')
            return parse_scan(path)

    def test_historical_fields(self):
        row = self.parse()['probes'][0]
        self.assertEqual(row['descriptor'], '0x00100100')
        self.assertEqual(row['instructions'], 100)
        self.assertNotIn('fpscr', row)

    def test_active_fpu_fields(self):
        row = self.parse('fpscr=00180000 loop_entries=4 fmacs=1 ')['probes'][0]
        self.assertEqual((row['fpscr'], row['loop_entries'], row['fmacs']), ('0x00180000', 4, 1))

    def test_outcome_count_rejected(self):
        with self.assertRaises(ValueError):
            self.parse(summary='success=0 rejected=1 limited=0 faulted=0')

    def test_error_cannot_be_clean(self):
        with self.assertRaises(ValueError):
            self.parse(error=' error=contract mismatch')

    def test_fault_retained(self):
        row = self.parse(outcome='fault', summary='success=0 rejected=0 limited=0 faulted=1', error=' error=contract mismatch')['probes'][0]
        self.assertEqual(row['error'], 'contract mismatch')


if __name__ == '__main__':
    unittest.main()
