import unittest

try:
    from build_ash_frame_data_matrix import _timing
except ModuleNotFoundError:
    from scripts.build_ash_frame_data_matrix import _timing


class FakeHitbox:
    box_type = "attack"
    slot = 0


class FakeRecord:
    def __init__(self, duration, attack=False):
        self.duration = duration
        self.hitboxes = [FakeHitbox()] if attack else []


class AshFrameDataMatrixTests(unittest.TestCase):
    def test_candidate_timing_marks_static_origin(self):
        result = _timing([FakeRecord(3), FakeRecord(2, True), FakeRecord(4)])
        self.assertEqual(result["startup"], 3)
        self.assertEqual(result["active"], 2)
        self.assertEqual(result["recovery"], 4)
        self.assertEqual(result["status"], "candidate-static-hitbox")

    def test_no_attack_is_unknown(self):
        result = _timing([FakeRecord(5)])
        self.assertEqual(result["status"], "unknown")


if __name__ == "__main__":
    unittest.main()
