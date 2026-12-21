"""Check retained device test archives and failed rebuilds from the repo root."""
import hashlib
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile


def snapshot():
    return {p: hashlib.sha256(p.read_bytes()).digest()
            for p in Path("build/games").rglob("*") if p.is_file()}


before = snapshot()
for game in ("skywire", "ricochet"):
    title = game.title()
    output = Path("build/games") / game
    pdx = output / f"{title}.pdx"
    cart = (output / f"{game}-1.crank").read_bytes()
    if not cart or cart not in (pdx / "pdex.so").read_bytes():
        raise ValueError(f"{game} cartridge mismatch")
    prefix = f"{title}-Test.pdx/"
    with ZipFile(output / f"{title}-Test.zip") as archive:
        names = ["pdex.bin", "pdxinfo", "LUA-LICENSE.txt"]
        if sorted(archive.namelist()) != sorted(prefix + n for n in names):
            raise ValueError("Unexpected ZIP layout")
        for name in names:
            if archive.read(prefix + name) != (pdx / name).read_bytes():
                raise ValueError(f"{name} mismatch")
        info = archive.read(prefix + "pdxinfo").decode().splitlines()
        expected = [f"name={title} Test", "author=Bill B.",
                    f"bundleID=invalid.example.crankhub.{game}.test"]
        if not set(expected).issubset(info):
            raise ValueError("Unexpected test identity")
    with tempfile.TemporaryDirectory() as empty:
        result = subprocess.run(["make", "game", f"GAME={game}", f"PLAYDATE_SDK_PATH={empty}"],
                                capture_output=True, text=True)
        if not result.returncode or f"{empty}/C_API/buildsupport/common.mk" not in result.stderr:
            raise RuntimeError(f"Expected a missing SDK failure: {result.stderr}")
    if snapshot() != before:
        raise RuntimeError(f"Failed {game} rebuild changed outputs")
    print(f"{title} test ZIP and failed rebuild checks passed")
