import struct
import tempfile
import unittest
from pathlib import Path

from audit_auxiliary_opcodes import audit


def make_uni(sec4, sec6):
    # Two-section synthetic UNI with valid relative directories.
    directory = struct.pack('<I', 2)
    directory += struct.pack('<I', (4 << 24) | 16)
    directory += struct.pack('<I', (6 << 24) | (16 + len(sec4)))
    directory += struct.pack('<I', 0xFFFFFFFF)
    return directory + sec4 + sec6


class AuxiliaryOpcodeTests(unittest.TestCase):
    def test_counts_auxiliary_terminators_and_opcode_sets(self):
        # one entry per section, each terminated by A05C
        sec4 = struct.pack('<2H', 1, 0) + struct.pack('<2H', 0xA001, 7) + struct.pack('<H', 0xA05C)
        sec6 = struct.pack('<2H', 1, 0) + struct.pack('<2H', 0xA030, 2) + struct.pack('<H', 0xA05C)
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'a.UNI').write_bytes(make_uni(sec4, sec6))
            result = audit(root)
        self.assertEqual(result['sections']['4']['terminators'], 1)
        self.assertEqual(result['sections']['6']['terminators'], 1)
        self.assertEqual(result['opcode_sets']['sec6_only'], ['0xA030'])


if __name__ == '__main__':
    unittest.main()
