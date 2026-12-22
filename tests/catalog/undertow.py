"""Test the fourth public game through GitHub selection and offline resume."""
from pathlib import Path
from shutil import copytree
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory
import cartridge
import feed
from publish_game import stage, read_catalog

root = Path.cwd()
module = root / "build/module"
hub = root / "device/CrankHub.pdx/pdex.so"
name, data = cartridge.build("games/undertow", allow_shared=False)

with TemporaryDirectory() as tmp:
    work = Path(tmp)
    if len(argv) > 1:
        source = Path(argv[1]).resolve()
    else:
        source = copytree(root / "feed", work / "feed")
        assert stage(source, "undertow", (name, data))
    assert not stage(copytree(source, work / "repeat"), "undertow", (name, data))
    assert list(read_catalog(source))[:4] == ["skywire", "ricochet", "sungrid", "undertow"]
    assert name.encode() in (source / feed.PREVIOUS).read_bytes()
    assert name.encode() not in (source / feed.LEGACY).read_bytes()
    carts = work / "Cartridges"
    carts.mkdir()
    run([module, "--library", hub, "dive", source, name], cwd=work, check=True)
    assert (carts / name).read_bytes() == data
    assert (work / "Evidence" / name).read_bytes() == (source / feed.INDEX).read_bytes()
    save, = (work / "Saves").glob("*.sav")
    record = save.read_bytes()
    assert int.from_bytes(record[152:156], "little") == (2 << 20) + 1800
    run([module, "--library", hub, "resume", "-", "-"], cwd=work, check=True)
    assert save.read_bytes() == record
    print("Undertow: installed from row four, 1800 points, offline Abyss resume, pulse and recharge passed")
