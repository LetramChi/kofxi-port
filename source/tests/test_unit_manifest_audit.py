import importlib.util
import json
import pathlib
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]


def load(name, relative):
    spec = importlib.util.spec_from_file_location(name, ROOT / relative)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


AUDIT = load("audit_unit_vs_manifest", "scripts/kofxi/audit_unit_vs_manifest.py")
RENDER = load("render_function_manifest_summary",
              "scripts/kofxi/render_function_manifest_summary.py")


class ReturnKindTests(unittest.TestCase):
    BASE = 0x8C000000

    def image(self, payload):
        handle = tempfile.NamedTemporaryFile(suffix=".bin", delete=False)
        handle.write(payload)
        handle.close()
        return AUDIT.Image(pathlib.Path(handle.name), self.BASE)

    def test_rts_with_delay_slot(self):
        image = self.image(b"\x00\x00\x0b\x00\x09\x00")
        self.assertEqual(image.return_kind(self.BASE, 6), "rts_delay")

    def test_bare_rts_means_the_delay_slot_is_excluded(self):
        image = self.image(b"\x00\x00\x0b\x00\x09\x00")
        self.assertEqual(image.return_kind(self.BASE, 4), "rts_only")

    def test_no_return(self):
        image = self.image(b"\x01\x00\x02\x00")
        self.assertEqual(image.return_kind(self.BASE, 4), "none")

    def test_outside_the_image_is_unreadable_not_a_false_negative(self):
        image = self.image(b"\x0b\x00\x09\x00")
        self.assertEqual(image.return_kind(self.BASE + 2, 4), "unreadable")
        self.assertEqual(image.return_kind(self.BASE, None), "unreadable")


class IntervalsTests(unittest.TestCase):
    def test_container_skips_predecessors_that_end_before_the_address(self):
        intervals = AUDIT.Intervals([(0x100, 0x110), (0x200, 0x300)])
        self.assertEqual(intervals.container(0x108), 0x100)
        self.assertEqual(intervals.container(0x1F0), None)
        self.assertEqual(intervals.container(0x200), None)
        self.assertEqual(intervals.container(0x2FF), 0x200)

    def test_container_picks_the_body_that_covers_the_address(self):
        intervals = AUDIT.Intervals([(0x100, 0x120), (0x110, 0x400)])
        self.assertEqual(intervals.container(0x300), 0x110)

    def test_starts_inside_excludes_the_start_and_the_end(self):
        intervals = AUDIT.Intervals([(0x100, 0x100), (0x108, 0x10C), (0x110, 0x120)])
        self.assertEqual(intervals.starts_inside(0x100, 0x120), 2)
        self.assertEqual(intervals.starts_inside(0x100, 0x108), 0)


class ClassifyTests(unittest.TestCase):
    def test_containment_outranks_the_return_at_the_end(self):
        self.assertEqual(AUDIT.classify_unit_only(container=0x100, inner_starts=3,
                                                  inner_manifest_starts=0,
                                                  unit_return="rts_delay"),
                         "interior_fragment")

    def test_over_merge_outranks_a_return(self):
        self.assertEqual(AUDIT.classify_unit_only(container=None, inner_starts=1,
                                                  inner_manifest_starts=0,
                                                  unit_return="rts_delay"),
                         "over_merge")

    def test_boundary_needs_a_return(self):
        self.assertEqual(AUDIT.classify_unit_only(container=None, inner_starts=0,
                                                  inner_manifest_starts=0,
                                                  unit_return="rts_only"),
                         "function_boundary")
        self.assertEqual(AUDIT.classify_unit_only(container=None, inner_starts=0,
                                                  inner_manifest_starts=0,
                                                  unit_return="none"),
                         "data_or_pool")

    def test_mismatch_names_the_end_with_return_evidence(self):
        self.assertEqual(AUDIT.classify_size_mismatch(manifest_return="rts_delay",
                                                      unit_return="none"),
                         "manifest_end_is_return")
        self.assertEqual(AUDIT.classify_size_mismatch(manifest_return="none",
                                                      unit_return="rts_delay"),
                         "unit_end_is_return")
        self.assertEqual(AUDIT.classify_size_mismatch(manifest_return="rts_only",
                                                      unit_return="rts_delay"),
                         "both_ends_are_returns")
        self.assertEqual(AUDIT.classify_size_mismatch(manifest_return="unreadable",
                                                      unit_return="none"),
                         "bytes_unavailable")
        self.assertEqual(AUDIT.classify_size_mismatch(manifest_return="none",
                                                      unit_return="none"),
                         "no_return_evidence")

    def test_over_merge_needs_a_longer_unit_past_a_proven_return(self):
        self.assertTrue(AUDIT.is_unit_over_merge(delta=10, manifest_return="rts_delay"))
        self.assertFalse(AUDIT.is_unit_over_merge(delta=-10, manifest_return="rts_delay"))
        self.assertFalse(AUDIT.is_unit_over_merge(delta=10, manifest_return="none"))

    def test_overshoot_needs_a_shorter_unit_after_the_real_return(self):
        self.assertTrue(AUDIT.is_manifest_overshoot(delta=-10, manifest_return="none",
                                                    unit_return="rts_delay"))
        self.assertFalse(AUDIT.is_manifest_overshoot(delta=10, manifest_return="none",
                                                     unit_return="rts_delay"))
        self.assertFalse(AUDIT.is_manifest_overshoot(delta=-10, manifest_return="rts_delay",
                                                     unit_return="rts_delay"))


class InventoryConsistencyTests(unittest.TestCase):
    """Guards for the two invariants C0 owes the rest of the plan."""

    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads(
            (ROOT / "docs/decomp/kofxi/function_manifest.json").read_text(encoding="utf-8"))
        cls.functions = cls.manifest["functions"]

    def test_every_key_is_a_canonical_lowercase_address(self):
        bad = [key for key in self.functions
               if key != f"0x{int(key, 16):08x}"]
        self.assertEqual(bad, [], "manifest keys must be 0x + 8 lower-case hex digits")

    def test_declared_counts_match_the_rows(self):
        self.assertEqual(self.manifest["function_count_address_unique"], len(self.functions))
        self.assertEqual(self.manifest["body_size_known_count"],
                         sum(row.get("body_size_bytes") is not None
                             for row in self.functions.values()))

    def test_derived_tables_must_declare_staleness(self):
        declaration_path = ROOT / "docs/decomp/kofxi/derived_tables_staleness.json"
        declaration = (json.loads(declaration_path.read_text(encoding="utf-8"))
                       if declaration_path.is_file() else None)
        reason = RENDER.require_declared_staleness(self.manifest, declaration)
        derived = self.manifest["reachability"]["functions"]
        if len(self.functions) == derived:
            self.assertIsNone(reason)
        else:
            self.assertEqual(declaration["inventory_addresses"], len(self.functions))
            self.assertEqual(declaration["derived_addresses"], derived)
            for path in declaration["evidence"]:
                self.assertTrue((ROOT / path).is_file(), path)
            self.assertTrue(declaration["reason"])

    def test_staleness_gate_rejects_silent_or_mismatched_tables(self):
        manifest = {"functions": {"0x0": {}, "0x4": {}}, "reachability": {"functions": 1}}
        with self.assertRaises(ValueError):
            RENDER.require_declared_staleness(manifest, None)
        mismatched = {"inventory_addresses": 2, "derived_addresses": 2, "reason": "x"}
        with self.assertRaises(ValueError):
            RENDER.require_declared_staleness(manifest, mismatched)
        declared = {"inventory_addresses": 2, "derived_addresses": 1, "reason": "x"}
        self.assertEqual(RENDER.require_declared_staleness(manifest, declared), "x")
        with self.assertRaises(ValueError):
            RENDER.require_declared_staleness(
                {"functions": {"0x0": {}}, "reachability": {"functions": 1}}, declared)


class SplitInventoryTests(unittest.TestCase):
    """The generated/overlay split must lose nothing and keep hand state separate."""

    @classmethod
    def setUpClass(cls):
        cls.generated = json.loads(
            (ROOT / "docs/decomp/kofxi/function_inventory.generated.json").read_text(encoding="utf-8"))
        cls.overlay = json.loads(
            (ROOT / "docs/decomp/kofxi/function_status.json").read_text(encoding="utf-8"))
        cls.manifest = json.loads(
            (ROOT / "docs/decomp/kofxi/function_manifest.json").read_text(encoding="utf-8"))

    def test_merge_reproduces_the_rendered_manifest(self):
        self.assertEqual(RENDER.merge_inventory(self.generated, self.overlay), self.manifest)

    def test_overlay_is_sparse_hand_state_only(self):
        for address, status in self.overlay["functions"].items():
            self.assertNotIn(None, status.values(), address)
            self.assertLessEqual(set(status), set(RENDER.HAND_FIELDS), address)

    def test_overlay_addresses_exist_in_generated(self):
        self.assertLessEqual(set(self.overlay["functions"]), set(self.generated["functions"]))

    def test_generated_rows_carry_no_hand_state(self):
        for address, fact in self.generated["functions"].items():
            self.assertLessEqual(set(fact["states"]), set(RENDER.TOOL_STATES), address)
            self.assertFalse(set(fact) & set(RENDER.HAND_ROW_FIELDS), address)

    def test_new_hand_fields_survive_the_merge(self):
        overlay = json.loads(json.dumps(self.overlay))
        overlay["functions"].setdefault("0x8c010000", {})
        overlay["functions"]["0x8c010000"].update(
            {"tier": "T2", "meets_tier": False, "evidence": ["fixture:a"]})
        row = RENDER.merge_inventory(self.generated, overlay)["functions"]["0x8c010000"]
        self.assertEqual(row["tier"], "T2")
        self.assertFalse(row["meets_tier"])
        self.assertEqual(row["evidence"], ["fixture:a"])
        self.assertEqual(row["states"], self.manifest["functions"]["0x8c010000"]["states"])

    def test_tier_requires_valid_tier_evidence_and_boolean_result(self):
        overlay = json.loads(json.dumps(self.overlay))
        status = overlay["functions"]["0x8c010000"]
        status.update({"tier": "T4", "meets_tier": False, "evidence": ["fixture:a"]})
        with self.assertRaises(ValueError):
            RENDER.check_inventory(self.manifest, self.generated, overlay)
        status["tier"] = "T3"
        status["meets_tier"] = "false"
        with self.assertRaises(ValueError):
            RENDER.check_inventory(self.manifest, self.generated, overlay)
        status["meets_tier"] = False
        status["evidence"] = []
        with self.assertRaises(ValueError):
            RENDER.check_inventory(self.manifest, self.generated, overlay)
        status["evidence"] = ["fixture:a"]
        status.pop("meets_tier")
        with self.assertRaises(ValueError):
            RENDER.check_inventory(self.manifest, self.generated, overlay)

    def test_check_inventory_rejects_a_hand_field_inside_generated(self):
        generated = json.loads(json.dumps(self.generated))
        generated["functions"]["0x8c010000"]["tier"] = "T1"
        with self.assertRaises(ValueError):
            RENDER.check_inventory(self.manifest, generated, self.overlay)

    def test_check_inventory_rejects_an_unknown_overlay_address(self):
        overlay = json.loads(json.dumps(self.overlay))
        overlay["functions"]["0xdeadbeef"] = {"compared": True}
        with self.assertRaises(ValueError):
            RENDER.check_inventory(self.manifest, self.generated, overlay)


if __name__ == "__main__":
    unittest.main()
