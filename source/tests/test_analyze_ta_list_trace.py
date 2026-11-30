import unittest

from scripts.analyze_ta_list_trace import summarize


class TaListTraceTests(unittest.TestCase):
    def test_links_sentinel_to_list_and_preserves_source_registers(self):
        events = [
            {"kind": "list", "frame": 10, "descriptor": 0x8C100000,
             "list": 0x8C200000, "words": [1, 2, 3, 4]},
            {"kind": "sentinel", "frame": 11, "address": 0x8C20000C,
             "pc": 0x8C043000, "regs": [7, 8]},
            {"kind": "sentinel", "frame": 11, "address": 0x8C300000,
             "pc": 0x8C043002, "regs": [9]},
        ]
        result = summarize(events)
        self.assertEqual(result["sentinel_count"], 2)
        self.assertEqual(result["linked"][0]["offset"], 12)
        self.assertEqual(result["linked"][0]["regs"], [7, 8])
        self.assertEqual(len(result["unlinked"]), 1)

    def test_does_not_infer_list_length_or_use_future_registration(self):
        events = [
            {"kind": "sentinel", "frame": 9, "address": 0x8C20000C, "pc": 1},
            {"kind": "list", "frame": 10, "descriptor": 4,
             "list": 0x8C200000, "words": [1, 2, 3, 4]},
            {"kind": "sentinel", "frame": 11, "address": 0x8C200010, "pc": 2},
        ]
        result = summarize(events)
        self.assertEqual(result["linked"], [])
        self.assertEqual(len(result["unlinked"]), 2)

    def test_counts_sq_sentinel_separately_and_reports_truncation(self):
        events = [
            {"kind": "sq_header", "frame": 7, "words": [0, 0, 3, 0xFFFFFFFF]},
            {"kind": "sq_header", "frame": 8, "words": [0, 0, 3, 12]},
            {"kind": "truncated", "limit": 20000},
        ]
        result = summarize(events)
        self.assertEqual(result["sq_headers"], 2)
        self.assertEqual(len(result["invalid_headers"]), 1)
        self.assertTrue(result["truncated"])

    def test_reports_unresolved_resource_headers_and_out_of_range_indices(self):
        events = [
            {"kind": "bind_texture", "resource": 12, "index": 4, "count": 4,
             "header": 0x25},
            {"kind": "bind_texture", "resource": 13, "index": 0, "count": 4,
             "header": 0x8CF96850},
        ]
        result = summarize(events)
        self.assertEqual(result["invalid_bindings"], [dict(events[0], out_of_range=True)])

    def test_reports_failed_resolutions_without_treating_pending_as_failure(self):
        events = [
            {"kind": "resolve_return", "resource": 12, "index": 4, "result": 0xFFFFFFFF},
            {"kind": "resolve_return", "resource": 12, "index": 3, "result": 0},
            {"kind": "resolve_return", "resource": 12, "index": 2, "result": 1},
        ]
        result = summarize(events)
        self.assertEqual(result["resolve_returns"], 3)
        self.assertEqual(result["resolve_failures"], events[:1])


if __name__ == "__main__":
    unittest.main()
