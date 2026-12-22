"""Install Relay from Downloads and resume a saved station without a network."""
from pathlib import Path
from shutil import copytree
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory

import cartridge
import feed
from publish_game import read_catalog, stage

root = Path.cwd()
hub = root / "device/CrankHub.pdx/pdex.so"
module = root / "build/module"
name, data = cartridge.build("games/relay", allow_shared=False)

with TemporaryDirectory() as tmp:
    work = Path(tmp)
    if len(argv) > 1:
        source = Path(argv[1]).resolve()
    else:
        source = copytree(root / "feed", work / "feed")
        for game in ("undertow", "raydash", "lantern", "relay"):
            assert stage(source, game, cartridge.build("games/" + game))
    assert list(read_catalog(source))[6] == "relay"
    for index in (feed.LEGACY, feed.PREVIOUS, feed.INDEX):
        assert name.encode() in (source / index).read_bytes()
    carts = work / "Cartridges"
    carts.mkdir()
    run([module, "--library", hub, "relay-install", source, name], cwd=work, check=True)
    assert (carts / name).read_bytes() == data
    assert (work / "Evidence" / name).read_bytes() == (source / feed.INDEX).read_bytes()
    save, = (work / "Saves").glob("*.sav")
    before = save.read_bytes()
    assert int.from_bytes(before[152:156], "little") == (2 << 20) + 300
    run([module, "--library", hub, "relay-offline", "-", "-"], cwd=work, check=True)
    assert save.read_bytes() == before
    print("Relay installed from row seven, BEST 300 retained after offline BASE resume")
