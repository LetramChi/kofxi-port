import unittest

from probe_sec3_context_entries import (
    BREAKPOINTS,
    INTERPRETER,
    RUNTIME_UPDATE_DISPATCH,
    SEC1_EVENT_BUILDER,
    CONTEXT_GATE_WATCHES,
    CONTEXT_GATE_ROUTE_BREAKPOINTS,
    action_sequence,
    read_hex_or_error,
)


class ProbeSec3ContextEntriesTests(unittest.TestCase):
    def test_instruments_both_indirect_callers_and_getter(self):
        self.assertIn(0x8C0B6388, BREAKPOINTS)
        self.assertIn(0x8C0B6440, BREAKPOINTS)
        self.assertIn(0x8C0BCA26, BREAKPOINTS)

    def test_script_interpreter_address_is_available_for_integrated_probe(self):
        self.assertEqual(INTERPRETER, 0x8C0BA950)

    def test_sec1_pipeline_addresses_are_available_for_integrated_probe(self):
        self.assertEqual(SEC1_EVENT_BUILDER, 0x8C0BB05C)
        self.assertEqual(RUNTIME_UPDATE_DISPATCH, 0x8C0B9234)

    def test_context_gate_watchpoints_cover_both_objects_and_fields(self):
        self.assertEqual(set(CONTEXT_GATE_WATCHES.values()), {
            "P1_object+0x490", "P1_object+0x49C",
            "P2_object+0x490", "P2_object+0x49C",
        })

    def test_context_gate_route_covers_classifier_and_both_writes(self):
        self.assertEqual(CONTEXT_GATE_ROUTE_BREAKPOINTS, {
            0x8C06E6D4: "context_gate_classifier_call",
            0x8C06E6D8: "context_gate_classifier_result",
            0x8C06E708: "context_gate_clear_bit_02_store",
            0x8C06E71A: "context_gate_set_bit_02_store",
        })

    def test_normal_actions_are_present_with_transition_actions(self):
        labels = {label for label, _ in action_sequence(True)}
        self.assertTrue({"forward", "special", "heavy-special"}.issubset(labels))
        self.assertIn("start", labels)

    def test_combat_input_sequence_has_real_variants(self):
        labels = {label for label, _ in action_sequence(False, True)}
        self.assertTrue({"crouching-lp", "floreal", "messidor", "jumping-lk"}
                        .issubset(labels))

    def test_control_addresses_keep_p2_health_in_team_record(self):
        from probe_sec3_context_entries import P2_TEAM
        self.assertEqual(P2_TEAM + 0x154, 0x8C27CEA0)

    def test_ko_probe_uses_player_structs_for_distance_control(self):
        from probe_sec3_context_entries import P1_PLAYER, P2_PLAYER
        self.assertEqual(P1_PLAYER, 0x8C196D3C)
        self.assertEqual(P2_PLAYER, 0x8C19978C)

    def test_gate_field_read_is_safe_before_player_creation(self):
        class NoPlayer:
            def read_mem(self, address, size):
                raise ValueError("no active player")

        self.assertEqual(read_hex_or_error(NoPlayer(), 0x8C196D3C + 0x490),
                         "unreadable:no active player")


if __name__ == "__main__":
    unittest.main()
