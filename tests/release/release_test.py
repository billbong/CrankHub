"""Regression cases for Playdate version and ZIP rules."""
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile
from release import ART, IDENTITY, bump, validate, verify


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        self.old = dict(IDENTITY, version="0.9.9", buildNumber="17")
        self.current = bump(self.old, "patch")

    def test_increments(self):
        for part, expected in (("patch", "0.9.10"), ("minor", "0.10.0"), ("major", "1.0.0")):
            new = bump(self.old, part)
            self.assertEqual((new["version"], new["buildNumber"]), (expected, "18"))
            validate(new, self.old)

    def test_rejects_reuse_skips_and_invalid_metadata(self):
        for change in (dict(version="0.9.9"), dict(version="0.9.8"), dict(version="0.10"),
                       dict(version="01.0.0"), dict(buildNumber="17"), dict(buildNumber="19"),
                       dict(bundleID="other.game"), dict(author="Unknown")):
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate({**self.current, **change}, self.old)

    def test_roundtrip(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "game.zip"
            with ZipFile(path, "w") as archive:
                archive.writestr("CrankHub.pdx/pdxinfo", "".join(
                    f"{k}={v}\n" for k, v in self.current.items()))
                archive.writestr("CrankHub.pdx/pdex.bin", b"Playdate PDX")
                archive.writestr("CrankHub.pdx/LUA-LICENSE.txt", b"fixture")
            with self.assertRaises(ValueError):
                verify(path, self.current)
            with ZipFile(path, "a") as archive:
                for name in ART:
                    archive.writestr("CrankHub.pdx/" + name, b"Playdate IMG")
            verify(path, self.current)
            with self.assertRaises(ValueError):
                verify(path, self.old)
            with ZipFile(path, "a") as archive:
                archive.writestr("CrankHub.pdx/pdex.so", b"simulator")
            with self.assertRaises(ValueError):
                verify(path, self.current)


if __name__ == "__main__":
    unittest.main()
