import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('texture_trace_analysis',
    Path(__file__).resolve().parents[1] / 'scripts/analyze_texture_trace.py')
analysis = importlib.util.module_from_spec(spec)
spec.loader.exec_module(analysis)


class FrameMappingTests(unittest.TestCase):
    def test_render_index_maps_to_guest_frame(self):
        frames = [(0, 0), (1, 10), (2, 20)]
        self.assertEqual(analysis.frame_for_render(frames, 1), 0)
        self.assertEqual(analysis.frame_for_render(frames, 3), 2)

    def test_out_of_range_render_clamps(self):
        frames = [(5, 0), (6, 10)]
        self.assertEqual(analysis.frame_for_render(frames, 0), 5)
        self.assertEqual(analysis.frame_for_render(frames, 99), 6)


if __name__ == '__main__':
    unittest.main()
