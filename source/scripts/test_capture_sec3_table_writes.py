import unittest

from capture_sec3_table_writes import unique_classes, selector_indices


class Sec3TableWriteHelpersTests(unittest.TestCase):
    def test_unique_classes_ignores_ff_and_preserves_order(self):
        self.assertEqual(unique_classes(bytes([2, 3, 2, 0xFF, 5, 3])), [2, 3, 5])

    def test_selector_indices(self):
        self.assertEqual(selector_indices(bytes([2, 3, 2, 0xFF]), 2), [0, 2])


if __name__ == "__main__":
    unittest.main()
