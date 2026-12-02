import unittest


class DescriptorSec3ProbeTests(unittest.TestCase):
    def test_field_offset_is_descriptor_plus_24(self):
        descriptor = 0x8CD2F8B6
        self.assertEqual(descriptor + 0x24, 0x8CD2F8DA)


if __name__ == "__main__":
    unittest.main()
