"""Unit tests for the captured-upload parser."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

import map_sec22_uploads as uploads  # noqa: E402


class UploadParserTests(unittest.TestCase):
    def test_round_trip(self):
        payload = bytes(range(32))
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "uploads.bin"
            path.write_bytes(
                struct.pack("<QIII", 123, 0x6B0000, 0x8C21C000, len(payload)) + payload
            )
            records = list(uploads.parse_uploads(path))
        self.assertEqual(len(records), 1)
        frame, dst, src, length, data = records[0]
        self.assertEqual(frame, 123)
        self.assertEqual(dst, 0x6B0000)
        self.assertEqual(src, 0x8C21C000)
        self.assertEqual(length, 32)
        self.assertEqual(data, payload)

    def test_truncated_record_is_ignored(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "uploads.bin"
            path.write_bytes(b"\x00" * 8)  # shorter than a header
            self.assertEqual(list(uploads.parse_uploads(path)), [])


if __name__ == "__main__":
    unittest.main()
