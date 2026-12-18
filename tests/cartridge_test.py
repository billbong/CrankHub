"""Validate the development catalog and packages independently of the C reader."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
import zlib
import cartridge
import catalog


class CartridgeTests(unittest.TestCase):
    def test_catalog(self):
        files = dict(catalog.files())
        index = json.loads(files.pop("catalog.json"))
        self.assertEqual(len(index["games"]), 3)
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

    def test_reject_invalid(self):
        with tempfile.TemporaryDirectory() as root:
            p = Path(root)
            meta = {"id": "test", "revision": 1, "title": "TEST", "hint": "PLAY"}
            (p / "cover.txt").write_text(("."*32+"\n")*16)
            (p / "main.lua").write_text("return 1")
            for changes in ({"id": "../escape"}, {"revision": 0}, {"title": "X"*10}, {"hint": "!"}):
                (p / "game.json").write_text(json.dumps({**meta, **changes}))
                with self.assertRaises(ValueError):
                    cartridge.build(p)
            (p / "game.json").write_text(json.dumps(meta))
            for bad in (b"", b"\x1bLua", b"xx\0", b"z"*16385):
                (p / "main.lua").write_bytes(bad)
                with self.assertRaises(ValueError):
                    cartridge.build(p)


if __name__ == "__main__":
    unittest.main()
