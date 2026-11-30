import importlib.util
from pathlib import Path
import unittest

SPEC = importlib.util.spec_from_file_location(
    "a029_inventory", Path(__file__).resolve().parents[1] /
    "scripts/kofxi/inventory_a029_dependencies.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class InventoryTests(unittest.TestCase):
    def test_calls_and_unknown_state(self):
        text = """static void fn_8c079230__resume(Ctx& c, Memory& m, std::uint32_t resume_pc);
static void fn_8c079230__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {
// 0x8c079230: test
c.r[0] = m.read32_fast(c.r[4]);
m.write8_at(0x8c079232u, c.r[4], 0);
call_guest_direct(c, m, 0x8c082616u, &fn_8c082616);
call_guest_direct(c, m, 0x8c082616u, &fn_8c082616);
call_indirect(c, m, target);
call_guest_indirect(c, m, target);
}
void fn_8c079230(Ctx& c, Memory& m) {}
"""
        row = MODULE.describe(text, 0x8C079230, {"body_size_bytes": 92})
        self.assertEqual(row["direct_targets"], ["0x8c082616"])
        self.assertEqual(row["indirect_call_sites"], 2)
        self.assertEqual(row["emitted_instruction_comments"], 1)
        self.assertEqual(row["memory_access_forms"], ["read32_fast", "write8_at"])
        self.assertIsNone(row["manifest_c_written"])

    def test_missing_body_fails(self):
        with self.assertRaises(ValueError):
            MODULE.body_for("", 0x8C079230)

    def test_emitted_body_missing_from_manifest_remains_unknown(self):
        text = ('static void fn_8c079230__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {\n}\n'
                'void fn_8c079230(Ctx& c, Memory& m) {}')
        row = MODULE.describe(text, 0x8C079230, {})
        self.assertFalse(row['manifest_record_present'])
        self.assertIsNone(row['body_size_bytes'])
        self.assertIsNone(row['manifest_c_written'])

    def test_current_semantic_bridges(self):
        source = (Path(__file__).resolve().parents[1] / 'decomp/kofxi/src/uni.c').read_text(encoding='utf-8')
        self.assertEqual([int(a, 16) for a in MODULE.semantic_bridges(source)],
                         sorted(set(MODULE.ADDRESSES) - {0x8C079230,0x8C0B1804,0x8C0824B8}))

    def test_truncated_body_fails(self):
        with self.assertRaises(ValueError):
            MODULE.body_for("static void fn_8c079230__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {", 0x8C079230)


if __name__ == "__main__":
    unittest.main()
