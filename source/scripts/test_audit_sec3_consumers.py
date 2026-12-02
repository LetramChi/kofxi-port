import tempfile
import unittest
from pathlib import Path

from audit_sec3_consumers import audit


class AuditSec3ConsumersTests(unittest.TestCase):
    def test_extracts_nearby_r5_constant_and_corpus_sizes(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            disasm = root / 'x.txt'
            disasm.write_text('''8C000100: mov #4,r5\n8C000102: bsr 0x8c0bcf20\n''')
            # count=1, one offset at +2, terminator, then six payload bytes
            # Use a valid directory with Sec3 at offset 12.
            sec3 = (4).to_bytes(2, 'little') + (0xFFFF).to_bytes(2, 'little') + bytes(4)
            uni = (1).to_bytes(4, 'little') + ((3 << 24) | 12).to_bytes(4, 'little') + (0xFFFFFFFF).to_bytes(4, 'little') + sec3
            (root / 'a.UNI').write_bytes(uni)
            result = audit(disasm, root)
        self.assertEqual(result['resolved_indices'], [4])
        self.assertEqual(result['resolved_indices_with_ghidra'], [2, 4, 5, 6])
        self.assertEqual(result['calls'][0]['callsite'], '0x8C000102')
        self.assertEqual(result['subtable_size_distribution']['0'], {'4': 1})


if __name__ == '__main__':
    unittest.main()
