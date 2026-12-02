import json
import tempfile
import unittest
from pathlib import Path

from analyze_action_selector_trace import analyze


ACTOR = 0x8C199B6C


def write_trace(root, events):
    trace = root / "action-selector-trace.ndjson"
    trace.write_text("\n".join(json.dumps(event) for event in events) + "\n")
    return trace


def write_events(root, actor=ACTOR, player=2):
    events = root / "events.ndjson"
    events.write_text(json.dumps({
        "kind": "sample",
        "players": [{"player": player, "object": actor}],
    }) + "\n")
    return events


def entry(frame, cycles, table, index, actor=ACTOR):
    return {"kind": "action_selector_entry", "frame": frame, "cycles": cycles,
            "actor": actor, "candidate_table_size": table, "stored_index": index}


def result(frame, cycles, index, status, actor=ACTOR):
    return {"kind": "action_candidate_result", "frame": frame, "cycles": cycles,
            "actor": actor, "stored_index": index, "status": status}


class AnalyzeActionSelectorTraceTests(unittest.TestCase):
    def test_table21_index4_and_table6_index4_are_not_merged(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            trace = write_trace(root, [
                # Result already in flight before the first entry: reported, not paired.
                result(1, 1, 4, 0xFFFF),
                entry(6258, 10, 21, 4),
                result(6258, 11, 4, 204),
                entry(6355, 20, 6, 4),
                result(6355, 21, 4, 0),
                entry(6400, 30, 21, 12),
                result(6400, 31, 12, 94),
            ])
            report = analyze(trace, write_events(root))
        self.assertEqual(len(report["initial_results_without_entry"]), 1)
        self.assertEqual(report["initial_results_without_entry"][0]["stored_index"], 4)
        self.assertEqual(report["unpaired_entries"], [])
        self.assertEqual(report["winning_candidates"]["2"]["21"]["4"], {"204": 1})
        self.assertEqual(report["winning_candidates"]["2"]["6"]["4"], {"0": 1})
        self.assertEqual(report["winning_candidates"]["2"]["21"]["12"], {"94": 1})

    def test_mismatched_index_is_an_error_and_is_not_paired(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            trace = write_trace(root, [
                entry(10, 1, 21, 4),
                result(10, 2, 5, 204),
            ])
            with self.assertRaises(ValueError):
                analyze(trace, write_events(root))

    def test_pending_entry_from_another_frame_is_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            trace = write_trace(root, [
                # The result of frame 10 is lost; a frame-20 result must not take it.
                entry(10, 1, 21, 4),
                result(20, 2, 4, 204),
            ])
            with self.assertRaises(ValueError):
                analyze(trace, write_events(root))

    def test_second_entry_while_pending_is_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            trace = write_trace(root, [
                entry(10, 1, 21, 4),
                # The first result is lost; a second invocation cannot be guessed.
                entry(20, 2, 6, 4),
                result(20, 3, 4, 0),
            ])
            with self.assertRaises(ValueError):
                analyze(trace, write_events(root))

    def test_trace_truncated_at_entry_is_reported(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            trace = write_trace(root, [entry(10, 1, 21, 4)])
            report = analyze(trace, write_events(root))
        self.assertEqual(report["pairs"], 0)
        self.assertEqual(len(report["unpaired_entries"]), 1)
        self.assertEqual(report["unpaired_entries"][0]["candidate_table_size"], 21)

    def test_second_initial_result_is_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            trace = write_trace(root, [
                result(1, 1, 4, 0xFFFF),
                result(2, 2, 4, 0xFFFF),
            ])
            with self.assertRaises(ValueError):
                analyze(trace, write_events(root))


if __name__ == "__main__":
    unittest.main()
