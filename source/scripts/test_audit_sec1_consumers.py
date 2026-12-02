import struct
import tempfile
import unittest
from pathlib import Path

from audit_sec1_consumers import STATIC_FIELD_MAP, audit


def uni_bytes(sections):
    header_size = 4 + 4 * len(sections) + 4
    cursor = header_size
    entries = []
    body = bytearray()
    for index in range(1, 23):
        data = sections.get(index)
        if data is None:
            continue
        entries.append((index, cursor))
        body += data
        cursor += len(data)
    directory = struct.pack("<I", len(entries))
    directory += b"".join(struct.pack("<I", (index << 24) | offset)
                              for index, offset in entries)
    return directory + struct.pack("<I", 0xFFFFFFFF) + bytes(body)


class Sec1ConsumerTests(unittest.TestCase):
    def test_static_consumer_reads_first_ten_words_only(self):
        self.assertEqual([field["word"] for field in STATIC_FIELD_MAP], list(range(11)))
        self.assertIn("low 5 bits", STATIC_FIELD_MAP[-1]["operation"])

    def test_extracts_static_fields(self):
        sec1 = bytearray(struct.pack("<5H", 10, 10, 10, 10, 10))
        sec1 += struct.pack("<H", 1) + struct.pack("<11H", 0, 0, 0x1201, 0, 0, 0x3504, 0, 0, 0, 0, 0)
        sec2 = bytearray(256)
        struct.pack_into("<4H", sec2, 0, 8, 104, 200, 216)
        sec3 = struct.pack("<5H", 10, 65535, 65535, 65535, 10) + struct.pack("<6H", 0x100, 0, 0, 0, 0, 0)
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "0004_0000.UNI"
            path.write_bytes(uni_bytes({1: bytes(sec1), 2: bytes(sec2), 3: sec3}))
            result = audit(Path(tmp))
        self.assertEqual(result["summary"]["routes"], 1)
        row = result["rows"][0]
        self.assertEqual(row["word0_selector"], 0)
        self.assertEqual(row["word2_high_selector"], 0x12)
        self.assertEqual(row["word5_mask_0x3f00"], 0x3500)


if __name__ == "__main__":
    unittest.main()
