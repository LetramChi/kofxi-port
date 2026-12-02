import unittest

from audit_sec1_fields import field_stats


class Sec1FieldTests(unittest.TestCase):
    def test_field_stats_preserves_zero_and_range(self):
        rows = [{"words": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]},
                {"words": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]}]
        stats = field_stats(rows)
        self.assertEqual(stats[0]["distinct"], 1)
        self.assertEqual(stats[0]["zero"], 2)
        self.assertEqual(stats[10]["min"], 10)
        self.assertEqual(stats[10]["max"], 10)


if __name__ == "__main__":
    unittest.main()
