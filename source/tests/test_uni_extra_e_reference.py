"""The differential oracle must retain emitted bodies without rewriting them."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "extra_e_reference", ROOT / "recomp/scripts/export_uni_extra_e_reference.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class ReferenceExtractionTests(unittest.TestCase):
    def test_preserves_body_and_wrapper_exactly(self):
        body = (
            "static void fn_8c095110__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {\n"
            "    if (resume_pc) { c.r[0] = 42; }\n"
            "}\n"
            "void fn_8c095110(Ctx& c, Memory& m) { fn_8c095110__resume(c, m, 0); }")
        declaration = "static void fn_8c095110__resume(Ctx& c, Memory& m, std::uint32_t resume_pc);\n"
        self.assertEqual(MODULE.extract(declaration + body + "\n// next body", "8c095110"), body)

    def test_missing_body_is_rejected(self):
        with self.assertRaises(ValueError):
            MODULE.extract("// incomplete", "8c095110")

    def test_missing_wrapper_is_rejected(self):
        with self.assertRaises(ValueError):
            MODULE.extract(
                "static void fn_8c095110__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {}",
                "8c095110")


if __name__ == "__main__":
    unittest.main()
