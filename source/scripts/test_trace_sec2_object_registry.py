import struct
import unittest
from trace_sec2_object_registry import (
    ROW_BASE, SLOT_BASE, STRIDE, descriptor, slot_address, compare_objects, literal_loads)


class RegistryEvidenceTests(unittest.TestCase):
    def test_known_descriptor_and_ignored_mode(self):
        self.assertEqual(descriptor(1, 2, 0x100), 0x125)
        self.assertEqual(descriptor(1, 2, 0x200), 0x225)
        self.assertEqual(slot_address(0x125), 0x8C27CE0C)
        self.assertEqual(slot_address(0x225), 0x8C27CE0C)

    def test_selected_and_nonselected_objects(self):
        # Distinct record pointers and distinct payload pointers.
        mem = {ROW_BASE: 0x2000, SLOT_BASE: 0x1000, SLOT_BASE + 4: 0x2000,
               0x1010: 0x8000, 0x2010: 0x9000}
        self.assertEqual(compare_objects(mem, 0, descriptor(0, 1, 0x100)), (0x9000, 0x9000))
        self.assertEqual(compare_objects(mem, 0, descriptor(0, 0, 0x100)), (0x9000, 0x8000))
        mem[ROW_BASE] = 0x1000
        self.assertEqual(compare_objects(mem, 0, descriptor(0, 1, 0x100)), (0x8000, 0x9000))
        mem[ROW_BASE + STRIDE] = 0x1000
        self.assertEqual(compare_objects(mem, 1, descriptor(0, 1, 0x100)), (0x8000, 0x9000))

    def test_incomplete_memory_not_assumed_equal(self):
        with self.assertRaises(KeyError):
            compare_objects({}, 0, 0x100)
        for args in ((4, 0, 0x100), (0, -1, 0x100), (0, 0, 0)):
            with self.assertRaises(ValueError):
                descriptor(*args)

    def test_long_load_alignment_and_truncation(self):
        code = struct.pack('<HHI', 0x0009, 0xD100, SLOT_BASE)
        self.assertEqual(literal_loads(code, 0x1000, {SLOT_BASE}), [
            {'load': '0x1002', 'pool': '0x1004', 'value': hex(SLOT_BASE), 'register': 1}])
        self.assertEqual(literal_loads(code[:-1], 0x1000, {SLOT_BASE}), [])


if __name__ == '__main__':
    unittest.main()
