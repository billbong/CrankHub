"""Validate the development catalog and packages independently of the C reader."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import zlib
import cartridge
import catalog


class CartridgeTests(unittest.TestCase):
    def test_catalog(self):
        files = dict(catalog.files())
        index = json.loads(files.pop("catalog.json"))
        self.assertEqual([g["id"] for g in index["games"]], ["skywire", "ricochet", "sungrid"])
        for item in index["games"]:
            data = files.pop(item["file"])
            self.assertEqual(len(data), item["bytes"])
            self.assertEqual(hashlib.sha256(data).hexdigest(), item["sha256"])
            self.assertEqual(data[:6], b"CRK\1\1\0")
            self.assertEqual(int.from_bytes(data[6:8], "little"), len(data)-132)
            self.assertEqual(int.from_bytes(data[-4:], "little"), zlib.crc32(data[:-4]))
            self.assertEqual(data[12:28].rstrip(b"\0").decode(), item["id"])
            self.assertEqual(data, (Path("build") / item["file"]).read_bytes())
        self.assertFalse(files)

    def test_checked_build_preserves_previous_package(self):
        with tempfile.TemporaryDirectory() as root:
            project = Path(root)
            for name in ("game.json", "cover.txt", "main.lua"):
                (project / name).write_bytes((Path("games/skywire") / name).read_bytes())
            cmd = [sys.executable, "scripts/cartridge.py", project, "--out", project, "--check"]
            name, original = cartridge.build(project)
            subprocess.run(cmd, check=True, capture_output=True)
            self.assertEqual((project / name).read_bytes(), original)
            for source, stage in [
                ("return 1", "Lua initialization"),
                ("return function() return 0,0,0 end,function() missing() end", "initial draw"),
                ("return function() return 0 end,function() end", "first update"),
            ]:
                (project / "main.lua").write_text(source)
                result = subprocess.run(cmd, capture_output=True, text=True)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(stage, result.stderr)
                self.assertEqual((project / name).read_bytes(), original)

    def test_runtime_checks_only_direct_calls(self):
        with tempfile.TemporaryDirectory() as root:
            p = Path(root)
            for name in ("game.json", "cover.txt"):
                (p / name).write_bytes((Path("games/skywire") / name).read_bytes())
            source = p / "main.lua"
            source.write_bytes(b'-- sprite()\nlocal note = "sweepcircle()"\n'
                               b'local docs = [=[memory()]=] --[==[tileat()]==]\n'
                               b'return function() return 0,0,0 end,function() end')
            self.assertEqual(cartridge.runtime(cartridge.build(p)[1]), 1)
            for call in (b"sprite -- make one\n (", b"memory --[[index]] (",
                         b"sweepcircle --[=[multi\nline]=] ("):
                source.write_bytes(call + b"1)")
                with self.assertRaises(ValueError):
                    cartridge.build(p)

    def test_reject_invalid(self):
        with tempfile.TemporaryDirectory() as root:
            p = Path(root)
            meta = {"id": "test", "revision": 1, "title": "TEST", "hint": "PLAY"}
            (p / "cover.txt").write_text(("."*32+"\n")*16)
            (p / "main.lua").write_text("return 1")
            for changes in ({"runtime": True}, {"runtime": 6}, {"id": "../escape"}, {"revision": 0}, {"title": "X"*10}, {"hint": "!"}):
                (p / "game.json").write_text(json.dumps({**meta, **changes}))
                with self.assertRaises(ValueError):
                    cartridge.build(p)
            (p / "game.json").write_text(json.dumps(meta))
            for bad in (b"", b"\x1bLua", b"xx\0", b"z"*16385, b"migrate()", b"sprite()", b"sweepcircle()", b"tilemap()", b"memory()", b"-- CrankHub runtime 2\nreturn 1"):
                (p / "main.lua").write_bytes(bad)
                with self.assertRaises(ValueError):
                    cartridge.build(p)


if __name__ == "__main__":
    unittest.main()
