"""Reproduce the five-download library, play Raydash and fetch three missing games."""
import sys
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

import cartridge
import feed
from publish_game import stage, read_catalog

root = Path.cwd()
hub = Path(sys.argv[2]).resolve() if len(sys.argv)>2 else root / "device/CrankHub.pdx/pdex.so"
module = root / "build/module"
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    if len(sys.argv)>1:
        source = Path(sys.argv[1]).resolve()
    else:
        source = copytree(root / "feed", work / "feed")
        for game in ("undertow", "raydash", "lantern", "relay", "lockmere"):
            assert stage(source, game, cartridge.build("games/"+game))
    index = (source / feed.INDEX).read_bytes()
    games = read_catalog(source)
    carts = work / "Cartridges"
    evidence = work / "Evidence"
    carts.mkdir()
    evidence.mkdir()
    for title in ("raydash", "ricochet", "skywire", "sungrid", "undertow"):
        name, data = games[title]
        (carts / name).write_bytes(data)
        (evidence / name).write_bytes(index)
    for case in ("after-ray", "after-restart"):
        run([module, "--library", hub, case, source, games["lantern"][0]], cwd=work, check=True)
        record, = (work / "Saves").glob("*.sav")
        if case == "after-ray":
            saved = record.read_bytes()
            assert int.from_bytes(saved[152:156], "little") == (5 << 20) + 3200
        else:
            assert record.read_bytes() == saved
    for name, data in games.values():
        assert (carts / name).read_bytes() == data
        assert (evidence / name).read_bytes() == index
    print("Raydash -> Downloads -> Lantern + Relay + Lockmere -> cold restart -> Downloads, BEST 3200 intact")
