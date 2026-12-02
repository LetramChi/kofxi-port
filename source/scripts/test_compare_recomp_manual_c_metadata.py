import json
import tempfile
import unittest
from pathlib import Path

from compare_recomp_manual_c import compare, probe_source_identity


class ProbeSourceIdentityTests(unittest.TestCase):
    def test_uses_matching_metadata_when_analysis_is_absent(self):
        with tempfile.TemporaryDirectory() as temporary:
            roots = [Path(temporary) / name for name in ("base", "candidate")]
            for root in roots:
                probe = root / "uni-probe"
                probe.mkdir(parents=True)
                (probe / "metadata.json").write_text(
                    json.dumps({"uni_sha256": "same-hash"}))
            self.assertEqual(
                probe_source_identity(*roots),
                ("same-hash", "matched_uni_probe_metadata_sha256",
                 "uni-probe/events.ndjson"))

    def test_rejects_metadata_present_on_only_one_side(self):
        with tempfile.TemporaryDirectory() as temporary:
            base, candidate = (Path(temporary) / name
                               for name in ("base", "candidate"))
            probe = base / "uni-probe"
            probe.mkdir(parents=True)
            (probe / "metadata.json").write_text(json.dumps({"uni_sha256": "x"}))
            candidate.mkdir()
            with self.assertRaisesRegex(ValueError, "metadata"):
                probe_source_identity(base, candidate)

    def test_rejects_different_metadata_hashes(self):
        with tempfile.TemporaryDirectory() as temporary:
            roots = [Path(temporary) / name for name in ("base", "candidate")]
            for root, digest in zip(roots, ("base-hash", "candidate-hash")):
                probe = root / "uni-probe"
                probe.mkdir(parents=True)
                (probe / "metadata.json").write_text(
                    json.dumps({"uni_sha256": digest}))
            with self.assertRaisesRegex(ValueError, "UNI probe source differs"):
                probe_source_identity(*roots)

    def test_comparison_without_probe_uses_outer_event_scope(self):
        with tempfile.TemporaryDirectory() as temporary:
            roots = [Path(temporary) / name for name in ("base", "candidate")]
            players = [{"object": 0x8C000100}, {"object": 0x8C000800}]
            events = [{"kind": "sample", "frame": 1, "fight_frame": 1,
                       "cycles": 100, "players": players}]
            for index, root in enumerate(roots):
                root.mkdir()
                (root / "scenario.json").write_text(json.dumps({
                    "seed": 1, "duration_frames": 1, "teams": [[1], [2]],
                    "orders": [[0], [0]], "leaders": [0, 0],
                    "binary_sha256": "binary", "status": "complete",
                    "manual_c_functions": "uni_select_input_action" if index else ""}))
                (root / "scenario.native").write_text("same input\n")
                (root / "console-flash.bin").write_bytes(b"flash")
                (root / "events.ndjson").write_text(
                    "".join(json.dumps(event) + "\n" for event in events))
                if index:
                    (root / "stderr.txt").write_text(
                        "kofxi C override entered: 0x8c0a4410 uni_select_input_action\n")
                for side in (1, 2):
                    (root / f"sample-1-p{side}.ram").write_bytes(bytes(0x600))
                (root / "sample-1.cycles").write_bytes((100).to_bytes(8, "little"))

            result = compare(*roots, function_name="uni_select_input_action",
                             function_address="0x8c0a4410")
            self.assertEqual(result["status"], "pass")
            self.assertEqual(result["source_identity"],
                             "matched_binary_and_initial_flash_no_uni_probe")
            self.assertIn("no UNI-probe", result["scope"])
            self.assertEqual(result["timing_status"], "equivalent")
            self.assertTrue(result["strict_equivalent"])

            (roots[1] / "sample-1.cycles").write_bytes((99).to_bytes(8, "little"))
            cycle_mismatch = compare(*roots,
                function_name="uni_select_input_action",
                function_address="0x8c0a4410")
            self.assertEqual(cycle_mismatch["status"], "pass")
            self.assertEqual(cycle_mismatch["timing_status"], "different")
            self.assertFalse(cycle_mismatch["strict_equivalent"])


if __name__ == "__main__":
    unittest.main()
