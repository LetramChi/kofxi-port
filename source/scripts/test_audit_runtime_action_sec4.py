import unittest

try:
    from audit_runtime_action_sec4 import _anim_ids
except ModuleNotFoundError:
    from scripts.audit_runtime_action_sec4 import _anim_ids


class RuntimeActionSec4Tests(unittest.TestCase):
    def test_a001_arguments_are_collected(self):
        self.assertEqual(_anim_ids([0xA001, 40, 0xA010, 0xA001, 116]), [40, 116])

    def test_empty_script_has_no_animation_ids(self):
        self.assertEqual(_anim_ids([]), [])


if __name__ == "__main__":
    unittest.main()
