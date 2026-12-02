"""Comprueba el verificador de ROM y que el set de referencia siga siendo el original.

Los dos primeros tests necesitan el ROM en el disco (no se versiona); se saltan si no está,
como el resto de pruebas que dependen de datos del usuario.
"""
import pathlib
import subprocess
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
VERIFY = ROOT / "scripts/verify_rom.py"
ORIGINAL = ROOT / "roms/kofxi_original.zip"
MODDED = ROOT / "kofxi_mod.zip"
DECRYPTED = ROOT / "decrypted"


def run(*args):
    return subprocess.run([sys.executable, str(VERIFY), *args],
                          capture_output=True, text=True)


class VerifyRomTests(unittest.TestCase):
    def test_usage_without_target_is_an_error(self):
        self.assertEqual(run().returncode, 2)

    @unittest.skipUnless(ORIGINAL.is_file(), "falta roms/kofxi_original.zip")
    def test_original_zip_passes(self):
        result = run("--zip", str(ORIGINAL))
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("Set original verificado", result.stdout)

    @unittest.skipUnless(MODDED.is_file(), "falta kofxi_mod.zip")
    def test_community_mod_is_rejected(self):
        result = run("--zip", str(MODDED))
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("bilinear", result.stdout)

    @unittest.skipUnless(DECRYPTED.is_dir(), "falta decrypted/")
    def test_decrypted_matches_the_manifest(self):
        result = run("--decrypted", str(DECRYPTED))
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("Set original verificado", result.stdout)

    @unittest.skipUnless(ORIGINAL.is_file(), "falta roms/kofxi_original.zip")
    def test_json_output_is_machine_readable(self):
        import json
        result = run("--zip", str(ORIGINAL), "--json")
        self.assertEqual(result.returncode, 0, result.stderr)
        report = json.loads(result.stdout)
        self.assertTrue(report["ok"])
        self.assertFalse(report["mod"])


if __name__ == "__main__":
    unittest.main()
