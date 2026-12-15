"""Run with python3 security/test_security.py from the checkout."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

import guard
import verify


class CatalogTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.tmp = Path(folder.name)

    def test_catalog_and_checksum_files(self):
        for tag, entry in verify.catalog().items():
            directory = verify.HERE.parent / "releases" / tag
            expected_files = set()
            for record in directory.glob("*SHA256.txt"):
                verify.verify({tag: entry}, tag, record)
                expected_files.add(record.name)
                for line in record.read_text().splitlines():
                    expected, name = line.split("  ", 1)
                    self.assertEqual(entry["assets"][name], expected)
                    expected_files.add(name)
            self.assertEqual(expected_files, set(entry["assets"]))

    def test_modified_catalog_and_signature(self):
        for changed in ("releases.json", "releases.json.sig"):
            for name in ("releases.json", "releases.json.sig"):
                shutil.copyfile(verify.HERE / name, self.tmp / name)
            file = self.tmp / changed
            data = file.read_bytes()
            file.write_bytes(bytes([data[0] ^ 1]) + data[1:])
            with self.assertRaises(ValueError):
                verify.catalog(self.tmp)

    def test_modified_unlisted_and_wrong_release(self):
        records = verify.catalog()
        file = self.tmp / "AKA-6.0-Windows.zip"
        file.write_bytes(b"changed")
        for tag, path in (("v6.0.0", file), ("v6.0.0", self.tmp / "unknown"),
                          ("missing", file), ("v5.1.0", file)):
            with self.assertRaises(ValueError):
                verify.verify(records, tag, path)


class GuardTests(unittest.TestCase):
    def test_destination_and_refs(self):
        guard.check_remote("https://github.com/" + guard.REPO + ".git")
        with self.assertRaises(ValueError):
            guard.check_remote("https://example.org/" + guard.REPO)
        for ref in ("refs/tags/v6.0.0", "refs/heads/main"):
            with self.assertRaises(ValueError):
                guard.check_refs(["(delete) " + "0" * 40 + " " + ref + " " + "1" * 40])

    def test_staged_content_even_if_worktree_changes(self):
        with tempfile.TemporaryDirectory() as directory:
            env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
            def git(*args):
                subprocess.run(["git", *args], cwd=directory, env=env, check=True)

            git("init", "-q")
            for filename, content, blocked in (
                ("plain", "safe", False), ("private.p12", "key", True),
                ("sentences.txt", "private", True), ("example", "ghp_" + "a" * 36, True),
                ("pem", "-----BEGIN " + "OPENSSH PRIVATE KEY-----", True),
            ):
                file = Path(directory) / filename
                file.write_text(content)
                git("add", "-f", filename)
                file.write_text("unstaged replacement")
                result = subprocess.run([os.sys.executable, str(verify.HERE / "guard.py")],
                                        cwd=directory, env=env, capture_output=True)
                self.assertEqual(result.returncode, int(blocked), filename)
                if blocked:
                    self.assertIn(b"Review private data", result.stderr)
                git("rm", "-q", "--cached", "-f", filename)


if __name__ == "__main__":
    unittest.main()
