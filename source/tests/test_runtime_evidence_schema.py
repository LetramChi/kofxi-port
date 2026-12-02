import importlib.util
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "generate_function_manifest", ROOT / "scripts/kofxi/generate_function_manifest.py")
GENERATOR = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(GENERATOR)


class RuntimeEvidenceSchemaTests(unittest.TestCase):
    def test_explicit_address_mapping_selects_exact_counters(self):
        report = {
            "passed": True,
            "frames": 100,
            "addresses": {
                "0x8c000100": {"entries": 12, "returns": 12},
                "0x8c000200": {"entries": 3, "returns": 3},
            },
        }
        self.assertEqual(
            GENERATOR.runtime_acceptance_counts(report, "0x8c000200"), (3, 3))

    def test_mapping_must_name_the_requested_address(self):
        report = {
            "passed": True,
            "frames": 100,
            "addresses": {"0x8c000100": {"entries": 12, "returns": 12}},
        }
        with self.assertRaisesRegex(ValueError, "no explicit counters"):
            GENERATOR.runtime_acceptance_counts(report, "0x8c000200")

    def test_parallel_address_list_is_rejected_as_ambiguous(self):
        report = {"passed": True, "frames": 100, "addresses": ["0x8c000100"]}
        with self.assertRaisesRegex(ValueError, "requires addresses"):
            GENERATOR.runtime_acceptance_counts(report, "0x8c000100")

    def test_counts_must_be_positive_and_balanced(self):
        report = {
            "passed": True,
            "frames": 100,
            "addresses": {"0x8c000100": {"entries": 12, "returns": 11}},
        }
        with self.assertRaisesRegex(ValueError, "Incomplete runtime"):
            GENERATOR.runtime_acceptance_counts(report, "0x8c000100")

    def test_boolean_counters_are_not_integer_measurements(self):
        report = {
            "passed": True,
            "frames": 100,
            "addresses": {"0x8c000100": {"entries": 1, "returns": True}},
        }
        with self.assertRaisesRegex(ValueError, "Incomplete runtime"):
            GENERATOR.runtime_acceptance_counts(report, "0x8c000100")

    def test_single_address_legacy_report_remains_supported(self):
        report = {
            "address": "0x8c000100",
            "passed": True,
            "frames": 100,
            "entries": 12,
            "returns": 12,
        }
        self.assertEqual(
            GENERATOR.runtime_acceptance_counts(report, "0x8c000100"), (12, 12))


if __name__ == "__main__":
    unittest.main()
