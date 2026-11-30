"""A rejected input must leave the previous release archive usable."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class AssetBundleTest(unittest.TestCase):
    def test_failed_rebuild_preserves_archive(self):
        script = Path(__file__).resolve().parents[1] / "tools/bundle_game_assets.py"
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "games"
            game = source / "demo"
            game.mkdir(parents=True)
            files = {}
            for name in ("first", "second"):
                data = name.encode()
                (game / name).write_bytes(data)
                files[f"demo/{name}"] = hashlib.sha256(data).hexdigest()
            (root / "GAME-ASSETS.json").write_text(json.dumps({"files": files}))
            output = root / "bundle.zip"
            command = [sys.executable, "-O", script, "--source", source, "--archive", output]
            subprocess.run(command, check=True, capture_output=True)
            good_archive = output.read_bytes()

            (game / "second").write_bytes(b"unexpected content")
            failed = subprocess.run(command, capture_output=True, text=True)
            self.assertNotEqual(failed.returncode, 0)
            self.assertIn("demo/second", failed.stderr)
            self.assertEqual(output.read_bytes(), good_archive)

            (game / "second").write_bytes(b"second")
            subprocess.run(command, check=True, capture_output=True)
            self.assertEqual(output.read_bytes(), good_archive)


if __name__ == "__main__":
    unittest.main()
