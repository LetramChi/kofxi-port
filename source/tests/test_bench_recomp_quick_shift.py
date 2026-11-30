import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('quick_shift_bench',
    Path(__file__).resolve().parents[1] / 'scripts/bench_recomp_quick_shift.py')
bench = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bench)


class FrameStatsTests(unittest.TestCase):
    def test_excludes_boot_and_uses_adjacent_frame_interval(self):
        rows = [dict(frame=i, host_nanoseconds=ns) for i, ns in enumerate(
            [0, 100_000_000, 110_000_000, 126_000_000, 151_000_000])]
        stats = bench.frame_stats(rows, 2)
        self.assertEqual(stats['frames'], 2)
        self.assertEqual(stats['max_ms'], 25)
        self.assertEqual(stats['p50_ms'], 16)
        self.assertEqual(stats['p99_ms'], 25)
        self.assertEqual(stats['over_20ms'], 1)

    def test_missing_combat_fails_instead_of_reporting_zero_cost(self):
        with self.assertRaises(ValueError):
            bench.frame_stats([dict(frame=0, host_nanoseconds=1)], 100)


if __name__ == '__main__':
    unittest.main()
