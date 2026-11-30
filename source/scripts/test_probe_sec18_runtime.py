from pathlib import Path
import unittest

from probe_sec18_runtime import ASH_UNI, DESCRIPTOR_WRITE_TARGETS, mode2_records
from probe_sprite_section_reader import (AUX_POINTER_TABLE, AUX_SLOT_SECTIONS,
                                         section3_subtable_offsets,
                                         section_entry_offset)


class Sec18Mode2ProbeTests(unittest.TestCase):
    def test_ash_mode2_candidate_is_third_128_byte_block(self):
        records = mode2_records()
        self.assertEqual(len(records), 16)
        self.assertEqual(records[0][0], 0xB8C)
        self.assertEqual(records[0][1], bytes.fromhex("401a401b400e400d"))
        self.assertEqual(records[15][0], 0xC04)
        self.assertEqual(len(records[15][1]), 8)

    def test_probe_source_exists(self):
        self.assertTrue(Path(ASH_UNI).is_file())

    def test_descriptor_write_targets_cover_upstream_gate_inputs(self):
        self.assertEqual(DESCRIPTOR_WRITE_TARGETS["P1"], 0x8C196E18)
        self.assertEqual(DESCRIPTOR_WRITE_TARGETS["upstream_r4_0"], 0x8C1967D8)
        self.assertEqual(DESCRIPTOR_WRITE_TARGETS["upstream_r4_1"], 0x8C199228)
        self.assertEqual(DESCRIPTOR_WRITE_TARGETS["sec18_global"], 0x8C35AB38)


class AuxiliarySectionProbeTests(unittest.TestCase):
    def test_sec20_entries_skip_the_16_byte_header(self):
        self.assertEqual(section_entry_offset(20, 0), 0x10)
        self.assertEqual(section_entry_offset(20, 14), 0x2C)

    def test_other_auxiliary_sections_are_zero_based(self):
        self.assertEqual(section_entry_offset(12, 1), 0x20)
        self.assertEqual(section_entry_offset(17, 1), 0x06)

    def test_runtime_aux_pointer_table_maps_slot_eight_to_sec20(self):
        self.assertEqual(AUX_POINTER_TABLE, 0x8C35B34C)
        self.assertEqual(AUX_SLOT_SECTIONS[8], 20)
        self.assertEqual(AUX_SLOT_SECTIONS[6], 18)

    def test_ash_sec3_directory_has_twelve_subtables(self):
        data = (Path(ASH_UNI).read_bytes())
        from pal_uni_parser import UNIFile
        offsets = section3_subtable_offsets(UNIFile.parse(data).sections[3].data)
        self.assertEqual(len(offsets), 12)
        self.assertEqual(offsets[:5], [0x1A, 0x49A, 0x4B2, 0x4B8, 0x4E8])

    def test_ash_sec3_entry_eleven_is_first_u16_record(self):
        data = Path(ASH_UNI).read_bytes()
        from pal_uni_parser import UNIFile
        section = UNIFile.parse(data).sections[3].data
        offsets = section3_subtable_offsets(section)
        self.assertEqual(offsets[11], 0x582)
        self.assertEqual(section[offsets[11]:offsets[11] + 2], bytes.fromhex("0000"))


if __name__ == "__main__":
    unittest.main()
