import unittest

from probe_sec3_getter_calls import GETTER, action_sequence


class ProbeSec3GetterCallsTests(unittest.TestCase):
    def test_getter_address_is_direct_descriptor_getter(self):
        self.assertEqual(GETTER, 0x8C0BCA26)

    def test_transition_actions_extend_normal_actions(self):
        normal = [label for label, _ in action_sequence(False)]
        transition = [label for label, _ in action_sequence(True)]
        self.assertTrue(set(normal).issubset(transition))
        self.assertIn("start", transition)


if __name__ == "__main__":
    unittest.main()
