import unittest

from analyze_versus_readiness import analyze


def observation(selected=0, char_id=255, action=65535, candidates=None):
    return {"kind": "readiness", "frame": 12000, "stable": 0,
            "players": [{"player": 1, "order_verified": True, "point": 0,
                         "human": 1, "expected_char": 2,
                         "selected_object": selected, "selected_char": char_id,
                         "selected_action": action}],
            "actors": candidates or []}


class ReadinessAnalysisTests(unittest.TestCase):
    def test_legacy_trace_does_not_imply_success(self):
        result = analyze([{"kind": "boot", "scene": 771}])
        self.assertEqual(result["status"], "insufficient_evidence")
        self.assertEqual(result["last_scene"], 771)

    def test_expected_actor_on_opposite_side_is_not_a_candidate(self):
        result = analyze([observation(candidates=[{"side": 2, "char_id": 2}])])
        self.assertFalse(result["players"]["1"]["investigate_actor_selection"])

    def test_expected_actor_elsewhere_flags_investigation_not_ready(self):
        result = analyze([observation(selected=123, char_id=0, action=0,
                                      candidates=[{"side": 1, "char_id": 2}])])
        self.assertTrue(result["players"]["1"]["investigate_actor_selection"])
        self.assertEqual(result["status"], "not_ready_in_observed_trace")
        self.assertEqual(result["players"]["1"]["unmet_conditions"],
                         ["selected_character_differs"])

    def test_absence_is_not_reported_as_actual_action_65535(self):
        result = analyze([observation()])
        self.assertEqual(result["players"]["1"]["unmet_conditions"],
                         ["selected_actor_absent"])

    def test_neutral_sample_does_not_replace_180_frame_ready_event(self):
        result = analyze([observation(selected=123, char_id=2, action=0)])
        self.assertFalse(result["ready"])
        self.assertEqual(result["players"]["1"]["unmet_conditions"], [])

    def test_error_is_preserved_even_after_ready(self):
        result = analyze([{"kind": "ready", "frame": 5000},
                          {"kind": "error", "message": "scenario failed"}])
        self.assertTrue(result["ready"])
        self.assertEqual(result["status"], "error_recorded")


if __name__ == "__main__":
    unittest.main()
