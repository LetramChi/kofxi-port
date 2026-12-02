import unittest
from types import SimpleNamespace

from report_sec10_hitbox_lineage import lineage


def box(slot, box_id, x=0):
    return SimpleNamespace(slot=slot, box_id=box_id, visual_param=4,
                           x_center=x, y_center=8, collision_half_h=10,
                           collision_half_w=12)


def record(offset, frame_id, mask, active, boxes):
    return SimpleNamespace(offset=offset, frame_id=frame_id, duration=1,
                           hitbox_mask=mask, hitbox_active=active,
                           hitboxes=boxes)


class Sec10HitboxLineageTests(unittest.TestCase):
    def test_active_slot_without_definition_is_reported_as_inherited(self):
        rows = lineage([
            record(0x1000, 10, 0x01, 0x01, [box(0, 1)]),
            record(0x101A, 11, 0x00, 0x01, []),
        ])
        self.assertEqual(rows[1]["defined_slots"], [])
        self.assertEqual(rows[1]["inherited_slots"], [0])
        self.assertEqual(rows[1]["effective_missing_slots"], [])
        self.assertEqual(rows[1]["effective_active"][0]["box_id"], 1)

    def test_added_removed_and_changed_slots_are_separate(self):
        rows = lineage([
            record(0x1000, 10, 0x03, 0x03, [box(0, 1), box(1, 2)]),
            record(0x101A, 11, 0x01, 0x01, [box(0, 3, x=2)]),
        ])
        self.assertEqual(rows[1]["inherited_slots"], [])
        self.assertEqual(rows[1]["removed_slots"], [1])
        self.assertEqual(rows[1]["changed_definition_slots"], [0])


if __name__ == "__main__":
    unittest.main()
