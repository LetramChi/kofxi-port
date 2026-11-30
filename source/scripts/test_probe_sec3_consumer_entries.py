import unittest

from probe_sec3_consumer_entries import (CATEGORY_CALLER, CATEGORY_CALLSITE,
                                         CATEGORY_RESOLVER_ENTRY,
                                         CATEGORY_RESOLVER_RETURN, CONSUMERS,
                                         BOOT_CODE_SIGNATURE,
                                         BOOT_CODE_SIGNATURE_ADDRESS,
                                         ROSTER_STATE_GLOBAL,
                                         ROSTER_STATE_MACHINE,
                                         ROSTER_REGISTER_CALLSITE,
                                         ROSTER_DEMO_SETUP,
                                         ROSTER_GAME_SETUP,
                                         ROSTER_GAME_REGISTER_CALLSITE,
                                         SCENE_SELECTOR, SCENE_SELECTOR_CALLSITE,
                                         SCENE_DISPATCHER,
                                         SCENE_TASK_UPDATE, SCENE_PRELOADER,
                                         SCENE_TASK_REGISTER,
                                         SCENE_SELECTOR_RESULT,
                                         SCENE_DISPATCH_CALLS,
                                         SCENE_TRANSITION_STATE,
                                         SCENE_TRANSITION_COUNT,
                                         TRANSITION_FAMILY_CALLERS, action_sequence,
                                         consumer_for_pc, read_runtime_indirect_targets,
                                         selected_transition_family_callers,
                                         force_category_source, force_win_setup)


class ProbeSec3ConsumerEntriesTests(unittest.TestCase):
    def test_all_pending_indices_have_a_consumer(self):
        self.assertEqual(set(CONSUMERS), {1, 7, 8, 9, 10, 11, 12})

    def test_shared_counted_consumer_is_not_split_by_pc(self):
        index, name = consumer_for_pc(0x8C0BD39E)
        self.assertEqual(index, 7)
        self.assertEqual(name, "combat_get_counted_parameter")

    def test_category_caller_is_available_as_separate_probe_target(self):
        self.assertEqual(CATEGORY_CALLER, 0x8C07F724)
        self.assertEqual(CATEGORY_RESOLVER_ENTRY, 0x8C07A3E2)
        self.assertEqual(CATEGORY_RESOLVER_RETURN, 0x8C07F756)
        self.assertEqual(CATEGORY_CALLSITE, 0x8C07FC16)

    def test_transition_family_callers_are_unique_and_include_main_route(self):
        self.assertEqual(len(TRANSITION_FAMILY_CALLERS), len(set(TRANSITION_FAMILY_CALLERS)))
        self.assertIn(0x8C080120, TRANSITION_FAMILY_CALLERS)

    def test_transition_family_filter_accepts_known_addresses(self):
        self.assertEqual(selected_transition_family_callers("0x8C07FFD8,0x8C080764"),
                         {0x8C07FFD8, 0x8C080764})

    def test_transition_sequence_contains_normal_actions(self):
        labels = [label for label, _ in action_sequence(True)]
        self.assertIn("start", labels)
        self.assertIn("menu-confirm", labels)
        self.assertIn("special", labels)

    def test_combat_sequence_contains_context_changing_inputs(self):
        labels = [label for label, _ in action_sequence(False, combat_inputs=True)]
        self.assertIn("crouching-lk", labels)
        self.assertIn("messidor", labels)
        self.assertIn("jumping-lk", labels)

    def test_force_category_source_rejects_other_values(self):
        with self.assertRaises(ValueError):
            force_category_source(None, 1)

    def test_sec3_11_roster_callsite_is_stable(self):
        from probe_sec3_consumer_entries import SEC3_11_CALLSITE
        self.assertEqual(SEC3_11_CALLSITE, 0x8C0CAD92)

    def test_boot_signature_points_at_sec3_11_literal(self):
        self.assertEqual(BOOT_CODE_SIGNATURE_ADDRESS, 0x8C0CADD4)
        self.assertEqual(BOOT_CODE_SIGNATURE, bytes.fromhex("84d20b8c"))

    def test_roster_state_global_is_stable(self):
        self.assertEqual(ROSTER_STATE_GLOBAL, 0x8C27CB98)
        self.assertEqual(ROSTER_STATE_MACHINE, 0x8C0CA0C8)
        self.assertEqual(ROSTER_REGISTER_CALLSITE, 0x8C0C9FF8)
        self.assertEqual(ROSTER_DEMO_SETUP, 0x8C0C9FB8)
        self.assertEqual(ROSTER_GAME_SETUP, 0x8C0CA038)
        self.assertEqual(ROSTER_GAME_REGISTER_CALLSITE, 0x8C0CA07A)

    def test_scene_dispatch_watch_points_match_ghidra_map(self):
        self.assertEqual(SCENE_SELECTOR, 0x8C0CD84C)
        self.assertEqual(SCENE_SELECTOR_CALLSITE, 0x8C0CBB56)
        self.assertEqual(SCENE_DISPATCHER, 0x8C0CD9C4)
        self.assertEqual(SCENE_TASK_UPDATE, 0x8C0CB978)
        self.assertEqual(SCENE_PRELOADER, 0x8C0CBA64)
        self.assertEqual(SCENE_TASK_REGISTER, 0x8C079B32)
        self.assertEqual(SCENE_SELECTOR_RESULT, 0x8C0CDA06)
        self.assertIn(0x8C0CDA52, SCENE_DISPATCH_CALLS)
        self.assertIn(0x8C0CDB20, SCENE_DISPATCH_CALLS)

    def test_transition_state_watch_points_match_gate_globals(self):
        self.assertEqual(SCENE_TRANSITION_STATE, 0x8C27CB64)
        self.assertEqual(SCENE_TRANSITION_COUNT, 0x8C27CB90)


if __name__ == "__main__":
    unittest.main()
