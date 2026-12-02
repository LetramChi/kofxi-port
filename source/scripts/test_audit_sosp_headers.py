import unittest

from audit_sosp_headers import summarize_pages


class SospHeaderTests(unittest.TestCase):
    def test_reports_raw_field_variation(self):
        first = bytearray(64)
        second = bytearray(64)
        first[4:6] = (0x100).to_bytes(2, "little")
        second[4:6] = (0x101).to_bytes(2, "little")
        first[6:8] = (0x360).to_bytes(2, "little")
        second[6:8] = (0x360).to_bytes(2, "little")
        first[8:12] = (0x1234).to_bytes(4, "little")
        second[8:12] = (0x5678).to_bytes(4, "little")
        result = summarize_pages([bytes(first), bytes(second)])
        self.assertEqual(result["page_count"], 2)
        self.assertEqual(result["fields"]["+0x04"]["unique_count"], 2)
        self.assertEqual(result["fields"]["+0x06"]["unique_count"], 1)
        self.assertEqual(result["fields"]["+0x08"]["max"], 0x5678)

    def test_rejects_short_header(self):
        with self.assertRaises(ValueError):
            summarize_pages([bytes(12)])


if __name__ == "__main__":
    unittest.main()
