"""Regression cases for Playdate version and ZIP rules."""
import struct
import tempfile
import zlib
import unittest
from pathlib import Path
from zipfile import ZipFile
from release import ART, IDENTITY, bump, validate, verify
from package import package


def device_binary():
    header = b"Playdate PDX" + bytes(20) + struct.pack("<4I", 32, 96, 1, 1)
    return header + zlib.compress(bytes(36))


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

    def test_invalid_arm_preserves_previous_zip(self):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work) / "CrankHub.pdx"
            (folder / "launcher").mkdir(parents=True)
            out = Path(work) / "hub.zip"
            for name in ART:
                (folder / name).write_bytes(b"Playdate IMG")
            (folder / "LUA-LICENSE.txt").write_text("fixture")
            (folder / "pdxinfo").write_text("".join(f"{k}={v}\n" for k, v in self.current.items()))
            arm = folder / "pdex.bin"
            data = device_binary()
            arm.write_bytes(data)
            package(folder, out, self.current)
            before = out.read_bytes()
            for broken in (data[:12], data[:-1], data + b"x", data[:48] + zlib.compress(bytes(32))):
                arm.write_bytes(broken)
                with self.assertRaises(ValueError):
                    package(folder, out, self.current)
                self.assertEqual(out.read_bytes(), before)

    def test_roundtrip(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "game.zip"
            with ZipFile(path, "w") as archive:
                archive.writestr("CrankHub.pdx/pdxinfo", "".join(
                    f"{k}={v}\n" for k, v in self.current.items()))
                archive.writestr("CrankHub.pdx/pdex.bin", device_binary())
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
