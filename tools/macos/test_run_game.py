from pathlib import Path
import json
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from run_game import prepare_game, select_driver
from build_moltenvk import RELEASE, build_driver


class PrepareGameTests(unittest.TestCase):
    def test_staging_preserves_original_data_and_existing_staged_settings(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "original"
            build = root / "build"
            (source / "Program").mkdir(parents=True)
            (source / "RESOURCE").mkdir()
            (source / "RESOURCE" / "shared").mkdir()
            (source / "RESOURCE" / "shared" / "test.txt").write_text("mod-specific definitions")
            original = b"Steam = 1\r\n; \xcf\xe8\xf0\xe0\xf2\xfb\r\n[script]\r\ncache_mode = 0\r\n"
            (source / "engine.ini").write_bytes(original)
            for name in ("techniques", "shared"):
                folder = build / "Release" / "resource" / name
                folder.mkdir(parents=True)
                (folder / "test.txt").write_text(name)

            stage = prepare_game(source, build)
            config = (stage / "engine.ini").read_bytes()
            self.assertEqual((source / "engine.ini").read_bytes(), original)
            self.assertIn(b"Steam = 0", config)
            self.assertIn(b"; \xcf\xe8\xf0\xe0\xf2\xfb", config)
            self.assertIn(b"window_borders = 1", config)
            self.assertTrue(config.endswith(b"[script]\r\ncache_mode = 0\r\n"))
            self.assertEqual((stage / "RESOURCE" / "shared" / "test.txt").read_text(), "mod-specific definitions")

            (stage / "engine.ini").write_bytes(config.replace(b"1280", b"1440"))
            prepare_game(source, build)
            self.assertIn(b"1440", (stage / "engine.ini").read_bytes())
            self.assertEqual((source / "engine.ini").read_bytes(), original)

    def test_refuses_unrecognized_staging_directory(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "original"
            (source / "Program").mkdir(parents=True)
            (source / "RESOURCE").mkdir()
            (source / "engine.ini").touch()
            build = root / "build"
            (build / "game").mkdir(parents=True)
            with self.assertRaisesRegex(ValueError, "unrecognized staging"):
                prepare_game(source, build)

    def test_refuses_overlapping_paths(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory)
            with self.assertRaisesRegex(ValueError, "must not overlap"):
                prepare_game(source, source)


class DriverTests(unittest.TestCase):
    def make_driver(self, directory: Path) -> Path:
        directory.mkdir(parents=True)
        (directory / "libMoltenVK.dylib").touch()
        driver = directory / "MoltenVK_icd.json"
        driver.write_text(json.dumps({"ICD": {"library_path": "./libMoltenVK.dylib"}}))
        return driver

    def test_prefers_local_driver_and_accepts_explicit_override(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            local = self.make_driver(build / "moltenvk")
            override = self.make_driver(build / "other")
            with patch("run_game.subprocess.check_output") as brew:
                self.assertEqual(select_driver(build), local)
                self.assertEqual(select_driver(build, override), override.resolve())
                brew.assert_not_called()

    def test_uses_homebrew_when_no_local_build_exists(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            prefix = build / "brew"
            driver = self.make_driver(prefix / "etc/vulkan/icd.d")
            with patch("run_game.subprocess.check_output", return_value=str(prefix) + "\n"):
                self.assertEqual(select_driver(build), driver)

    def test_incomplete_local_driver_is_an_error_not_a_fallback(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            driver = self.make_driver(build / "moltenvk")
            driver.with_name("libMoltenVK.dylib").unlink()
            with self.assertRaisesRegex(ValueError, "library is missing"):
                select_driver(build)
            with self.assertRaisesRegex(ValueError, "manifest is missing"):
                select_driver(build, build / "missing.json")

    def test_local_build_checks_xcode_before_creating_sources(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory) / "build"
            with patch("build_moltenvk.platform.system", return_value="Darwin"), \
                    patch("build_moltenvk.platform.machine", return_value="arm64"), \
                    patch("build_moltenvk.run", side_effect=subprocess.CalledProcessError(1, "xcodebuild")) as run:
                with self.assertRaises(subprocess.CalledProcessError):
                    build_driver(build)
                run.assert_called_once_with("xcodebuild", "-version")
            self.assertFalse(build.exists())

    def test_build_publishes_portable_driver_after_validation(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory).resolve()
            source = build / "_deps/moltenvk-src"
            library = source / "Package/Latest/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib"
            library.parent.mkdir(parents=True)
            library.write_bytes(b"test driver")
            with patch("build_moltenvk.platform.system", return_value="Darwin"), \
                    patch("build_moltenvk.platform.machine", return_value="arm64"), \
                    patch("build_moltenvk.subprocess.check_output", side_effect=[RELEASE + "\n", b""]), \
                    patch("build_moltenvk.subprocess.run", return_value=subprocess.CompletedProcess([], 1)), \
                    patch("build_moltenvk.run") as run:
                manifest = build_driver(build)
            self.assertEqual(manifest, build / "moltenvk/MoltenVK_icd.json")
            data = json.loads(manifest.read_text())
            self.assertEqual(data, {
                "file_format_version": "1.0.0",
                "ICD": {"library_path": "./libMoltenVK.dylib", "api_version": "1.4.0",
                        "is_portability_driver": True},
            })
            self.assertEqual((manifest.parent / data["ICD"]["library_path"]).read_bytes(), b"test driver")
            self.assertEqual(select_driver(build), manifest)
            run.assert_any_call("./fetchDependencies", "--macos", cwd=source)
            self.assertEqual(run.call_args.args, ("lipo", str(library), "-verify_arch", "arm64"))
            self.assertFalse(list(manifest.parent.glob("*.tmp")))

    def test_failed_build_does_not_publish_manifest(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory).resolve()
            source = build / "_deps/moltenvk-src"
            source.mkdir(parents=True)
            with patch("build_moltenvk.platform.system", return_value="Darwin"), \
                    patch("build_moltenvk.platform.machine", return_value="arm64"), \
                    patch("build_moltenvk.subprocess.check_output", side_effect=[RELEASE + "\n", b""]), \
                    patch("build_moltenvk.subprocess.run", return_value=subprocess.CompletedProcess([], 1)), \
                    patch("build_moltenvk.run", side_effect=[
                        None, None, None, None, subprocess.CalledProcessError(1, "xcodebuild"),
                    ]):
                with self.assertRaises(subprocess.CalledProcessError):
                    build_driver(build)
            self.assertFalse((build / "moltenvk/MoltenVK_icd.json").exists())

    def test_failed_architecture_check_does_not_publish_driver(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory).resolve()
            source = build / "_deps/moltenvk-src"
            library = source / "Package/Latest/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib"
            library.parent.mkdir(parents=True)
            library.write_bytes(b"wrong architecture")
            with patch("build_moltenvk.platform.system", return_value="Darwin"), \
                    patch("build_moltenvk.platform.machine", return_value="arm64"), \
                    patch("build_moltenvk.subprocess.check_output", side_effect=[RELEASE + "\n", b""]), \
                    patch("build_moltenvk.subprocess.run", return_value=subprocess.CompletedProcess([], 1)), \
                    patch("build_moltenvk.run", side_effect=[
                        None, None, None, None, None, subprocess.CalledProcessError(1, "lipo"),
                    ]) as run:
                with self.assertRaises(subprocess.CalledProcessError):
                    build_driver(build)
                self.assertEqual(run.call_args.args, ("lipo", str(library), "-verify_arch", "arm64"))
            self.assertFalse((build / "moltenvk").exists())


if __name__ == "__main__":
    unittest.main()
