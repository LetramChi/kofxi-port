import unittest
from types import SimpleNamespace

from characterize_orphan_animations import characterize


def record(state=0, flags=0, box_id=1, extra=b""):
    return SimpleNamespace(state=state, flags=flags, flags2=7, flags3=256,
                           xflags=0, extra=extra, frame_id=0,
                           hitboxes=[SimpleNamespace(box_id=box_id)])


class OrphanCharacterizationTests(unittest.TestCase):
    def test_separates_reachable_ids_and_counts_signatures(self):
        animations = [
            SimpleNamespace(anim_id=3, records=[record(state=1)]),
            SimpleNamespace(anim_id=8, records=[record(state=2, box_id=0x20,
                                                        extra=b"x"), record(state=2)]),
        ]
        result = characterize(animations, {3})
        self.assertEqual(result["groups"]["reachable"]["animations"], 1)
        self.assertEqual(result["groups"]["orphan"]["animations"], 1)
        self.assertEqual(result["groups"]["orphan"]["state"], {"2": 2})
        self.assertEqual(result["groups"]["orphan"]["with_attack_box"], 1)
        self.assertEqual(result["groups"]["orphan"]["with_extra_records"], 1)

    def test_marks_outside_pool_ids(self):
        animations = [SimpleNamespace(anim_id=9, records=[record()])]
        animations[0].records[0].frame_id = 12
        result = characterize(animations, set(), descriptor_count=10)
        self.assertEqual(result["groups"]["orphan"]["frame_id_outside_local_pool"], 1)
        self.assertEqual(result["groups"]["orphan"]["outside_animation_ids"], [9])

    def test_empty_group_is_valid(self):
        result = characterize([], set())
        self.assertEqual(result["total_animations"], 0)
        self.assertEqual(result["groups"]["orphan"]["frame_count"], {})


if __name__ == "__main__":
    unittest.main()
