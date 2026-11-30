import struct
import unittest
from trace_sec2_flag_consumers import direct_calls, classify_byte, dispatch_evidence


class DirectCallsTests(unittest.TestCase):
    def test_signed_displacement_and_pc_bias(self):
        code = struct.pack('<HH', 0xB002, 0xBFFD)
        self.assertEqual(direct_calls(code, 0x1000, {0x1008, 0x1000}), [
            {'call': '0x1000', 'target': '0x1008'},
            {'call': '0x1002', 'target': '0x1000'}])

    def test_ignore_bra_unrequested_and_trailing_byte(self):
        self.assertEqual(direct_calls(struct.pack('<HH', 0xA000, 0xB001) + b'\xff',
                                      0x1000, {0x1004}), [])


class DispatchByteTests(unittest.TestCase):
    bounds = (9, 15, 35, 47, 62, 73, 79, 121, 127, 175,
              191, 193, 200, 208, 215, 229, 237, 242, 253, 255)

    def test_research_boundaries(self):
        expected = {127: (8, 5), 128: (9, 0), 175: (9, 47),
                    176: (10, 0), 191: (10, 15), 192: (11, 0),
                    0: (0, 0), 255: (19, 1)}
        for value, route in expected.items():
            self.assertEqual(classify_byte(value, self.bounds), route)

    def test_complete_partition(self):
        from collections import Counter
        counts = Counter(classify_byte(v, self.bounds)[0] for v in range(256))
        self.assertEqual([counts[i] for i in range(20)],
                         [10, 6, 20, 12, 15, 11, 6, 42, 6, 48,
                          16, 2, 7, 8, 7, 14, 8, 5, 11, 2])

    def test_reject_invalid_input_and_layout(self):
        for value in (-1, 256):
            with self.assertRaises(ValueError):
                classify_byte(value, self.bounds)
        for bounds in ((), self.bounds[:-1], (9,) * 19 + (255,),
                       self.bounds[:-1] + (254,)):
            with self.assertRaises(ValueError):
                classify_byte(0, bounds)
        with self.assertRaises(ValueError):
            dispatch_evidence(b'', 0x8C010000)


if __name__ == '__main__':
    unittest.main()
