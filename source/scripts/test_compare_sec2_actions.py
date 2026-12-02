import struct
import unittest
from compare_sec2_actions import dispatch_lookup


class DispatchLookupTests(unittest.TestCase):
    def table(self):
        data = bytearray(40)
        struct.pack_into('<4H', data, 0, 8, 24, 65535, 65535)
        struct.pack_into('<3H', data, 8, 3, 0, 1)
        struct.pack_into('<HBB', data, 14, 108, 1, 2)
        struct.pack_into('<HBB', data, 18, 109, 0, 0)
        return data

    def test_zero_type_preserved(self):
        row = dispatch_lookup(self.table(), 1)
        self.assertEqual((row['sec4_entry'], row['type']), (109, 0))

    def test_next_block_and_padding_not_records(self):
        self.assertEqual(dispatch_lookup(self.table(), 2)['status'], 'outside_dispatch')
        self.assertEqual(dispatch_lookup(self.table(), -1)['status'], 'outside_dispatch')

    def test_invalid_directory(self):
        for data in (b'', b'\x03\x00abc', b'\x10\x00', b'\x02\x00'):
            self.assertEqual(dispatch_lookup(data, 0)['status'], 'invalid_sec5')


if __name__ == '__main__':
    unittest.main()
