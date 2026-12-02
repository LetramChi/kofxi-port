import json
import tempfile
import unittest
from pathlib import Path

from extract_context_classes import extract, tuple_of


def ram_hex(class_byte, state_byte):
    ram = bytearray(0x600)
    ram[0x3EC] = class_byte
    ram[0xF7] = state_byte
    return ram.hex()


def sample(object_address, char_id, action_id, class_byte, state_byte=0):
    return {"kind": "sample", "frame": 1, "objects": [
        {"object": object_address, "char_id": char_id, "actionID": action_id,
         "ram_hex": ram_hex(class_byte, state_byte)}]}


def write_events(rows):
    handle = tempfile.NamedTemporaryFile("w", suffix=".ndjson", delete=False)
    for row in rows:
        handle.write(json.dumps(row) + "\n")
    handle.close()
    return Path(handle.name)


class ContextClassTests(unittest.TestCase):
    def test_tuple_reads_class_state_and_object(self):
        parsed = tuple_of({"object": 0x8C196D3C, "char_id": 0, "actionID": 95,
                           "ram_hex": ram_hex(0x20, 7)})
        self.assertEqual(parsed, (0x8C196D3C, 0, 95, 7, 0x20))

    def test_object_without_dump_is_skipped(self):
        self.assertIsNone(tuple_of({"object": 0x8C196D3C, "char_id": 0, "actionID": 95}))

    def test_deterministic_tuple_is_not_reported(self):
        path = write_events([sample(0x8C196D3C, 0, 95, 0x20),
                             sample(0x8C196D3C, 0, 95, 0x20)])
        report = extract([path])
        self.assertEqual(report["tuples"], 1)
        self.assertEqual(report["inconsistent_tuples"], [])
        self.assertEqual(report["classes"]["32"]["actions"], [95])

    def test_same_object_with_two_classes_is_an_error(self):
        path = write_events([sample(0x8C196D3C, 0, 95, 0x20),
                             sample(0x8C196D3C, 0, 95, 0x30)])
        report = extract([path])
        self.assertEqual(len(report["inconsistent_tuples"]), 1)
        self.assertEqual(report["inconsistent_tuples"][0]["classes"], {"32": 1, "48": 1})

    def test_shared_tuple_from_two_objects_is_not_an_error(self):
        # Un efecto/proyectil comparte char_id y actionID con el jugador: no es inconsistencia.
        path = write_events([sample(0x8C196D3C, 0, 0, 0x00),
                            sample(0x8C1A3504, 0, 0, 0x40)])
        report = extract([path])
        self.assertEqual(report["inconsistent_tuples"], [])
        self.assertEqual(len(report["shared_tuples"]), 1)
        self.assertEqual(report["shared_tuples"][0]["classes"],
                         {"0": [0x8C196D3C], "64": [0x8C1A3504]})

    def test_file_without_samples_is_rejected(self):
        path = write_events([{"kind": "header", "version": 1}])
        with self.assertRaises(ValueError):
            extract([path])


if __name__ == "__main__":
    unittest.main()
