import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from audit_sprite_references import (audit_uni, parse_sec12_config,
                                     parse_triplet_table, summarize_tile_coverage)
from pal_uni_parser import UNIFile, get_tile_refs


class SpriteReferenceTests(unittest.TestCase):
    def test_sec12_matches_tile_pool(self):
        data = bytearray(32)
        data[:12] = bytes.fromhex("0100e0ab0300200008000800")
        result = parse_sec12_config(bytes(data), 3 * 32)
        self.assertTrue(result["header_size_valid"])
        self.assertTrue(result["tile_count_matches_sec22"])

    def test_triplet_prefix_is_bounded(self):
        result = parse_triplet_table(bytes(range(18)), 3)
        self.assertTrue(result["complete_prefix"])
        self.assertEqual(result["records"][1][0], 0x0706)
        self.assertTrue(result["finite_float_count"])

    def test_triplet_prefix_rejects_short_table(self):
        result = parse_triplet_table(bytes(range(12)), 3)
        self.assertFalse(result["complete_prefix"])
        self.assertEqual(result["mapped_records"], 2)

    def test_tile_coverage_reports_holes_and_invalid_refs(self):
        result = summarize_tile_coverage([0, 1, 1, 3, 7], 8)
        self.assertEqual(result["unique_valid_tile_count"], 4)
        self.assertEqual(result["unreferenced_tile_count"], 4)
        self.assertEqual(result["contiguous_valid_runs"], [[0, 1], [3, 3], [7, 7]])
        result = summarize_tile_coverage([0, 9], 8)
        self.assertEqual(result["invalid_unique_values"], [9])
        result = summarize_tile_coverage([0, 0xFFFF], 8)
        self.assertEqual(result["sentinel_ffff_reference_count"], 1)
        self.assertEqual(result["invalid_non_sentinel_values"], [])

    def test_ash_has_bounded_sprite_links(self):
        result = audit_uni(Path("fs_extracted/0004_0000.UNI"))
        self.assertEqual(result["status"], "analyzed")
        summary = result["summary"]
        self.assertGreater(summary["frame_id_valid_records"], 3000)
        # Con la frontera del runtime todo frame_id cae en el pool de la Sec11:
        # las 21 "excepciones" (957..1003, tile_ref 0) eran registros fantasma
        # que la heuristica de firma inventaba.
        self.assertEqual(summary["frame_id_invalid_records"], 0)
        self.assertEqual(summary["frame_id_invalid_provenance"], [])
        self.assertEqual(summary["decoded_tile_reference_invalid_count"], 0)
        self.assertEqual(summary["orphan_tile_details"][0]["tile"], 30809)
        self.assertGreater(summary["orphan_tile_details"][0]["nonzero_byte_count"], 0)
        self.assertGreater(summary["sosb_13"]["entry_count"], 0)
        self.assertTrue(summary["sec14_prefix"]["complete_prefix"])
        self.assertTrue(summary["sec16_prefix"]["complete_prefix"])

    def test_ash_descriptor_padding_is_not_a_tile_reference(self):
        uni = UNIFile.parse(Path("fs_extracted/0004_0000.UNI").read_bytes())
        refs = get_tile_refs(uni.tile_descriptors[892])
        self.assertEqual(len(refs), 67)
        self.assertNotIn(0xFFFF, refs)

    def test_frame_ids_are_always_inside_the_descriptor_pool(self):
        # Criterio de verdad del link frame_id -> Sec11 en todo el corpus: con
        # la frontera del runtime no queda ni un frame_id fuera del pool (los
        # 979 "global/special IDs" eran registros fantasma de la heuristica).
        files = sorted(Path("fs_extracted").glob("*.UNI"))
        results = [audit_uni(path) for path in files]
        analyzed = [item for item in results if item["status"] == "analyzed"]
        invalid = [item for item in analyzed
                   if item["summary"]["frame_id_invalid_records"]]
        total = sum(item["summary"]["frame_id_invalid_records"]
                    for item in analyzed)
        self.assertTrue(analyzed)
        self.assertEqual(invalid, [])
        self.assertEqual(total, 0)


if __name__ == "__main__":
    unittest.main()
