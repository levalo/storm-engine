from pathlib import Path
import tempfile
import unittest

from run_game import prepare_game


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


if __name__ == "__main__":
    unittest.main()
