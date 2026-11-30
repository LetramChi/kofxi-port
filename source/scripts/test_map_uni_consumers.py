import unittest
import tempfile
from pathlib import Path

from map_uni_consumers import build_report


class MapUniConsumersTests(unittest.TestCase):
    def test_fixture_maps_sections_and_callers(self):
        text = "\n".join([
            "8C0BC866: bsr 0x8c0bc7f0",
            "8C0BC8B0: bsr 0x8c0bc7f0",
            "8C0BD000: rts",
        ])
        with tempfile.TemporaryDirectory() as td:
            fixture = Path(td) / "fixture.disasm"
            fixture.write_text(text, encoding="utf-8")
            report = build_report(fixture)
        getters = {x["section"]: x for x in report["getters"]}
        self.assertEqual(getters["Sec3"]["address"], "0x8c0bca26")
        self.assertEqual(getters["Sec3"]["descriptor_offset"], 0x24)
        self.assertEqual(getters["Sec2"]["descriptor_offset"], 0x20)
        self.assertEqual(getters["Sec2"]["direct_callers"], ["0x8c0bc866", "0x8c0bc8b0"])
        self.assertEqual(report["dispatcher"]["fields"]["Sec6"]["descriptor_offset"], 0x10)

    def test_runtime_parameter_selector_is_not_sec3_getter(self):
        with tempfile.TemporaryDirectory() as td:
            fixture = Path(td) / "fixture.disasm"
            fixture.write_text("8C0BCB22: bsr 0x8c0bcee8\n", encoding="utf-8")
            report = build_report(fixture)
        self.assertNotIn("0x8c0bcee8", {x["address"] for x in report["getters"]})
        selectors = {x["address"]: x for x in report["runtime_selectors"]}
        self.assertTrue(selectors["0x8c0bcee8"]["not_a_direct_sec3_getter"])
        self.assertEqual(selectors["0x8c0bcee8"]["direct_callers"], ["0x8c0bcb22"])


if __name__ == "__main__":
    unittest.main()
