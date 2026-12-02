import unittest

from scripts.analyze_ram_arena_trace import summarize, summarize_entry


class RamArenaTraceTests(unittest.TestCase):
    def entry(self, sizes=(10, 10), requested=400):
        arena, first, second = 0x8C001004, 0x8C002000, 0x8C003000
        return {"kind": "ram_alloc_entry", "frame": 7, "caller": 0x8C0E910C,
                "arena": arena, "cursor": first, "bytes": requested, "supported": True,
                "nodes": [[first, second, sizes[0]], [second, arena, sizes[1]],
                          [arena, first, 0]], "stop": first}

    def test_distinguishes_fragmentation_from_total_shortage(self):
        entry = self.entry()
        result = summarize_entry(entry)
        self.assertTrue(result["valid_list"])
        self.assertEqual(result["classification"], "fragmented")
        self.assertEqual(result["free_bytes_including_headers"], 640)
        self.assertEqual(result["largest_payload_bytes"], 288)
        self.assertEqual(result["required_units"], 14)
        self.assertEqual(summarize_entry(self.entry(requested=640))["classification"],
                         "insufficient_total")

    def test_accounts_for_allocation_header_and_exact_fit(self):
        self.assertEqual(summarize_entry(self.entry(requested=288))["classification"], "fits")
        self.assertEqual(summarize_entry(self.entry(requested=289))["classification"], "fragmented")

    def test_rejects_broken_cycles_unsupported_and_overlapping_blocks(self):
        for change in ["link", "stop", "supported", "overlap"]:
            entry = self.entry()
            if change == "link":
                entry["nodes"][0][1] = 0
            elif change == "stop":
                entry["stop"] = 0
            elif change == "supported":
                entry["supported"] = False
            else:
                entry["nodes"][0][2] = 256
            self.assertEqual(summarize_entry(entry)["classification"], "invalid_or_unsupported")

    def test_empty_or_truncated_trace_is_not_evidence_of_available_memory(self):
        entry = self.entry()
        entry["nodes"] = []
        self.assertFalse(summarize_entry(entry)["valid_list"])
        result = summarize([entry, {"kind": "truncated"}])
        self.assertTrue(result["truncated"])
