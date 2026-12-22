"""Download, play, inspect, remove, reinstall, then resume without network."""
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
name, data = cartridge.build("games/raydash", allow_shared=False)
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    if len(argv) > 1:
        source = Path(argv[1]).resolve()
    else:
        source = copytree(root / "feed", work / "feed")
        assert stage(source, "undertow", cartridge.build("games/undertow"))
        assert stage(source, "raydash", (name, data))
    assert not stage(copytree(source, work / "repeat"), "raydash", (name, data))
    assert list(read_catalog(source))[4] == "raydash"
    for old in (feed.PREVIOUS, feed.LEGACY):
        assert name.encode() not in (source / old).read_bytes()
    carts = work / "Cartridges"
    carts.mkdir()
    run([module, "--library", hub, "ray", source, name], cwd=work, check=True)
    assert (carts / name).read_bytes() == data
    assert (work / "Evidence" / name).read_bytes() == (source / feed.INDEX).read_bytes()
    save, = (work / "Saves").glob("*.sav")
    record = save.read_bytes()
    assert int.from_bytes(record[152:156], "little") == (5 << 20) + 3200
    run([module, "--library", hub, "stars", "-", "-"], cwd=work, check=True)
    assert save.read_bytes() == record
    print("Raydash: row five, 3200 points, game info, removal, reinstall and offline map six passed")
