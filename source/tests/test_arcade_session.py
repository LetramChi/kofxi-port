import importlib.util
import json
import pathlib
import shutil
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "run_recomp_arcade", ROOT / "scripts/run_recomp_arcade.py")
ARCADE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ARCADE)


def v1_session(directory, *, seed=7, audio=True):
    directory = pathlib.Path(directory)
    shutil.copyfile(ARCADE.DEFAULT_FLASH, directory / "console-flash-initial.bin")
    (directory / "aw-bios-flash-initial.bin").write_bytes(b"\xff" * 0x20000)
    (directory / "inputs.csv").write_text("0,0,0,0,0,0,0,0,0\n1,65535,0,0,0,0,0,0,0\n")
    prefix = "/Users/someone/kofxi_aw_modding/"
    metadata = {
        "version": 1,
        "mode": "record",
        "status": "complete",
        "seed": seed,
        "max_frames": 2,
        "keyframe_every": 3600,
        "audio_enabled": audio,
        "binary": prefix + "build/recomp/games/kofxi/kofxi_boot",
        "binary_sha256": "00" * 32,
        "rom_directory": prefix + "decrypted",
        "rom_sha256": {"ax3201p01.fmem1.dec": "11" * 32},
        "instrumentation_environment": {"KOFXI_C_FUNCS": "0x8c08258c",
                                        "KOFXI_DECRYPTED_DIR": prefix + "decrypted"},
        "initial_console_flash_sha256": ARCADE.digest(ARCADE.DEFAULT_FLASH),
        "initial_aw_bios_flash_sha256": ARCADE.digest(directory / "aw-bios-flash-initial.bin"),
        "input_frames": None,
        "command": [prefix + "build/recomp/games/kofxi/kofxi_boot", "--config",
                    prefix + "recomp/games/kofxi/kofxi.toml", "--rtc-seed", str(seed),
                    "--max-frames", "2", "--window", "--present-mode", "vsync"],
    }
    (directory / "session.json").write_text(json.dumps(metadata, indent=2) + "\n")
    return metadata


class ButtonMapTests(unittest.TestCase):
    def test_canonical_bits_come_from_the_header(self):
        buttons = ARCADE.button_map()
        self.assertEqual(buttons["blowback"], 1 << 0)
        self.assertEqual(buttons["hp"], 1 << 1)
        self.assertEqual(buttons["lp"], 1 << 2)
        self.assertEqual(buttons["start"], 1 << 3)
        self.assertEqual(buttons["hk"], 1 << 9)
        self.assertEqual(buttons["lk"], 1 << 10)
        self.assertEqual(buttons["coin"], 1 << 11)

    def test_aliases_agree_with_their_canonical_name(self):
        buttons = ARCADE.button_map()
        self.assertEqual(buttons["light_punch"], buttons["lp"])
        self.assertEqual(buttons["heavy_punch"], buttons["hp"])
        self.assertEqual(buttons["light_kick"], buttons["lk"])
        self.assertEqual(buttons["heavy_kick"], buttons["hk"])

    def test_missing_table_is_an_error(self):
        with tempfile.NamedTemporaryFile("w", suffix=".h", delete=False) as handle:
            handle.write("// nothing\n")
        with self.assertRaises(ValueError):
            ARCADE.button_map(pathlib.Path(handle.name))


class PathTests(unittest.TestCase):
    def test_inside_the_repository_is_relative(self):
        self.assertEqual(ARCADE.repo_relative(ROOT / "scripts"), "scripts")

    def test_outside_the_repository_is_none(self):
        self.assertIsNone(ARCADE.repo_relative(pathlib.Path("/etc/hosts")))

    def test_flash_descriptor_names_reproducible_images(self):
        self.assertTrue(ARCADE.flash_descriptor(ARCADE.DEFAULT_FLASH,
                                                ARCADE.DEFAULT_FLASH)["image"]
                        .startswith("repo-default:"))
        with tempfile.NamedTemporaryFile("wb", suffix=".bin", delete=False) as handle:
            handle.write(b"\xff" * 0x20000)
        descriptor = ARCADE.flash_descriptor(pathlib.Path(handle.name))
        self.assertEqual(descriptor["image"], "erased:131072")
        with tempfile.NamedTemporaryFile("wb", suffix=".bin", delete=False) as handle:
            handle.write(b"\x01\x02")
        descriptor = ARCADE.flash_descriptor(pathlib.Path(handle.name))
        self.assertEqual(descriptor["image"], "file")


class DecryptedDirectoryTests(unittest.TestCase):
    def make_rom_set(self, directory, names=None):
        directory = pathlib.Path(directory)
        directory.mkdir(parents=True, exist_ok=True)
        for name in names or ARCADE.ROM_FILES:
            (directory / name).write_bytes(b"rom")
        return directory

    def test_default_rom_directory_is_exported_for_the_child(self):
        with tempfile.TemporaryDirectory() as directory:
            roms = self.make_rom_set(directory)
            env = {}
            selected = ARCADE.prepare_decrypted_directory(env, default=roms)
            self.assertEqual(selected, roms.resolve())
            self.assertEqual(env["KOFXI_DECRYPTED_DIR"], str(roms.resolve()))
            self.assertNotIn("KOFXI_DECRYPTED_DIR", ARCADE.environment_block(env))

    def test_explicit_rom_directory_is_normalized_and_exported(self):
        with tempfile.TemporaryDirectory() as directory:
            roms = self.make_rom_set(pathlib.Path(directory) / "roms")
            env = {"KOFXI_DECRYPTED_DIR": str(roms / ".")}
            selected = ARCADE.prepare_decrypted_directory(env)
            self.assertEqual(selected, roms.resolve())
            self.assertEqual(env["KOFXI_DECRYPTED_DIR"], str(roms.resolve()))

    def test_incomplete_rom_set_fails_closed(self):
        with tempfile.TemporaryDirectory() as directory:
            roms = self.make_rom_set(directory, names=(ARCADE.ROM_FILES[0],))
            with self.assertRaisesRegex(ValueError, "Faltan ROM descifradas"):
                ARCADE.prepare_decrypted_directory({}, default=roms)


class CheatEnvironmentTests(unittest.TestCase):
    def test_cheat_tokens_survive_filter_and_are_recordable(self):
        env = ARCADE.child_environment({
            "KOFXI_CHEATS": "judge1,time10,cpustop",
            "KOFXI_UNKNOWN_EXPERIMENT": "not-preserved",
            "HOME": "/tmp/user",
        })
        self.assertEqual(env["KOFXI_CHEATS"], "judge1,time10,cpustop")
        self.assertNotIn("KOFXI_UNKNOWN_EXPERIMENT", env)
        self.assertEqual(ARCADE.environment_block(env)["KOFXI_CHEATS"],
                         "judge1,time10,cpustop")
        self.assertIn("KOFXI_CHEATS", ARCADE.PRESERVED_ENV)

    def test_mutable_cheat_file_fails_closed(self):
        with self.assertRaisesRegex(ValueError, "KOFXI_CHEATS_FILE no es hermético"):
            ARCADE.child_environment({"KOFXI_CHEATS_FILE": "/tmp/live-cheats.txt"})


class SettingsIsolationTests(unittest.TestCase):
    def test_recording_uses_an_immutable_arcade_settings_snapshot(self):
        with tempfile.TemporaryDirectory() as directory:
            out = pathlib.Path(directory)
            descriptor, runtime_settings = ARCADE.session_settings_files(out)
            initial = out / "settings-initial.txt"
            self.assertEqual(descriptor["file"], "settings-initial.txt")
            self.assertEqual(descriptor["source"], "arcade-defaults")
            self.assertEqual(descriptor["sha256"], ARCADE.digest(initial))
            self.assertEqual(initial.read_bytes(), b"mode=arcade\n")
            runtime_settings.write_text("mode=versus\n")
            self.assertEqual(initial.read_bytes(), b"mode=arcade\n")

    def test_replay_uses_verified_session_snapshot_not_user_settings(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            source = root / "source"
            out = root / "replay"
            source.mkdir()
            descriptor, _ = ARCADE.session_settings_files(source)
            copied, runtime_settings = ARCADE.session_settings_files(
                out, source_dir=source, descriptor=descriptor)
            self.assertEqual(copied, descriptor)
            self.assertEqual(runtime_settings.read_bytes(), b"mode=arcade\n")

    def test_replay_rejects_missing_or_modified_snapshot(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            source = root / "source"
            source.mkdir()
            descriptor, _ = ARCADE.session_settings_files(source)
            with self.assertRaisesRegex(ValueError, "no registra un settings"):
                ARCADE.session_settings_files(root / "missing", source_dir=source)
            (source / "settings-initial.txt").write_bytes(b"mode=versus\n")
            with self.assertRaisesRegex(ValueError, "SHA-256"):
                ARCADE.session_settings_files(
                    root / "tampered", source_dir=source, descriptor=descriptor)

    def test_replay_refuses_legacy_sessions_without_settings_provenance(self):
        with self.assertRaisesRegex(ValueError, "no registra settings"):
            ARCADE.replay_settings_descriptor({"version": 2, "initial_state": {}})

    def test_launcher_uses_session_local_settings_without_mode_override(self):
        self.assertEqual(
            ARCADE.arcade_mode_arguments(pathlib.Path("/run/session/settings.txt")),
            ["--settings", "/run/session/settings.txt"])


class ValidationTests(unittest.TestCase):
    def base(self):
        return {"version": 2, "paths": {"binary": "build/x", "decrypted": "decrypted"},
                "button_map": ARCADE.button_map(),
                "identity": {"repository_commit": None, "submodule_commit": None,
                             "patch_series_sha256": None, "binary_sha256": "aa"},
                "initial_state": {"console_flash": {"image": "erased:1", "sha256": "bb"},
                                  "aw_bios_flash": {"image": "erased:1", "sha256": "cc"},
                                  "rtc_seed": 1, "launcher_mode": "headless"},
                "environment": {"KOFXI_C_FUNCS": "0x8c0a082e"}}

    def test_minimal_session_passes(self):
        ARCADE.validate_session_v2(self.base())

    def test_absolute_path_is_rejected(self):
        metadata = self.base()
        metadata["paths"]["binary"] = "/Users/someone/build/x"
        with self.assertRaises(ValueError):
            ARCADE.validate_session_v2(metadata)

    def test_windows_absolute_path_is_rejected(self):
        metadata = self.base()
        metadata["paths"]["binary"] = "C:/build/x"
        with self.assertRaises(ValueError):
            ARCADE.validate_session_v2(metadata)

    def test_missing_button_is_rejected(self):
        metadata = self.base()
        del metadata["button_map"]["blowback"]
        with self.assertRaises(ValueError):
            ARCADE.validate_session_v2(metadata)

    def test_unrecorded_identity_is_allowed_but_must_be_declared(self):
        metadata = self.base()
        del metadata["identity"]["patch_series_sha256"]
        with self.assertRaises(ValueError):
            ARCADE.validate_session_v2(metadata)

    def test_environment_must_be_kofxi_scoped(self):
        metadata = self.base()
        metadata["environment"]["HOME"] = "/home/x"
        with self.assertRaises(ValueError):
            ARCADE.validate_session_v2(metadata)


class UpgradeTests(unittest.TestCase):
    def test_v1_becomes_a_valid_v2_session(self):
        with tempfile.TemporaryDirectory() as directory:
            v1_session(directory)
            metadata = ARCADE.upgrade_session(directory)
            ARCADE.validate_session_v2(metadata)
            self.assertEqual(metadata["source_format"], "arcade-session-v1")
            self.assertEqual(metadata["paths"],
                             {"binary": "build/recomp/games/kofxi/kofxi_boot",
                              "config": "recomp/games/kofxi/kofxi.toml",
                              "decrypted": "decrypted", "inputs": "inputs.csv"})
            self.assertEqual(metadata["paths_outside_repository"], [])
            self.assertIsNone(metadata["identity"]["repository_commit"])
            self.assertEqual(metadata["identity"]["unrecorded"],
                             ["repository_commit", "submodule_commit", "patch_series_sha256"])
            self.assertEqual(metadata["identity"]["binary_sha256"], "00" * 32)
            self.assertEqual(metadata["initial_state"]["console_flash"]["image"],
                             "repo-default:recomp/defaults/kofxi_unlocked_console_flash.bin")
            self.assertEqual(metadata["initial_state"]["aw_bios_flash"]["image"],
                             "erased:131072")
            self.assertEqual(metadata["initial_state"]["rtc_seed"], 7)
            self.assertEqual(metadata["initial_state"]["launcher_mode"], "window")
            self.assertEqual(metadata["initial_state"]["present_mode"], "vsync")
            self.assertEqual(metadata["environment"], {"KOFXI_C_FUNCS": "0x8c08258c"})
            self.assertEqual(metadata["input_frames"], 2)
            self.assertNotIn("/Users/", (pathlib.Path(directory) / "session.json").read_text())

    def test_second_upgrade_is_refused_without_force(self):
        with tempfile.TemporaryDirectory() as directory:
            v1_session(directory)
            ARCADE.upgrade_session(directory)
            with self.assertRaises(ValueError):
                ARCADE.upgrade_session(directory)
            ARCADE.upgrade_session(directory, force=True)

    def test_force_upgrade_preserves_replay_settings_metadata(self):
        with tempfile.TemporaryDirectory() as directory:
            v1_session(directory)
            metadata = ARCADE.upgrade_session(directory)
            descriptor, _ = ARCADE.session_settings_files(directory)
            metadata["initial_state"].update(
                game_mode="arcade", settings_file=descriptor)
            path = pathlib.Path(directory) / "session.json"
            path.write_text(json.dumps(metadata, indent=2) + "\n")
            upgraded = ARCADE.upgrade_session(directory, force=True)
            self.assertEqual(upgraded["initial_state"]["game_mode"], "arcade")
            self.assertEqual(upgraded["initial_state"]["settings_file"], descriptor)

    def test_missing_config_path_cannot_be_relativized(self):
        with tempfile.TemporaryDirectory() as directory:
            v1_session(directory)
            path = pathlib.Path(directory) / "session.json"
            metadata = json.loads(path.read_text())
            metadata["command"] = [token for token in metadata["command"]
                                   if not token.endswith("kofxi.toml")]
            path.write_text(json.dumps(metadata))
            with self.assertRaises(ValueError):
                ARCADE.upgrade_session(directory)


class RecordedSessionTests(unittest.TestCase):
    SESSION = ROOT / "artifacts/arcade-runs/r01-manual-20261109-02/session.json"

    def test_recorded_session_is_v2_and_valid(self):
        metadata = json.loads(self.SESSION.read_text())
        ARCADE.validate_session_v2(metadata)
        self.assertEqual(metadata["version"], 2)
        self.assertEqual(metadata["paths"]["inputs"], "inputs.csv")
        self.assertEqual(metadata["paths"]["binary"],
                         "build/recomp/games/kofxi/kofxi_boot")
        self.assertEqual(metadata["identity"]["binary_sha256"],
                         metadata["binary_sha256"])
        self.assertTrue(all(key.startswith("KOFXI_") for key in metadata["environment"]))
        self.assertEqual(metadata["initial_state"]["console_flash"]["image"],
                         "repo-default:recomp/defaults/kofxi_unlocked_console_flash.bin")
        self.assertEqual(metadata["input_frames"], 24000)
        self.assertEqual(metadata["rom_sha256"]["ax3201p01.fmem1.dec"],
                         "6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657")


if __name__ == "__main__":
    unittest.main()
