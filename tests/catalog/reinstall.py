"""Remove the public library, install Skywire then Sungrid, and reopen offline."""
from base64 import b64decode
from pathlib import Path
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory

root = Path.cwd()
module = root / "build/module"
hub = root / "device/CrankHub.pdx/pdex.so"
feed = Path(argv[1] if len(argv) > 1 else "feed").resolve()
index = (feed / "runtime.txt").read_bytes()
sky, sun, ric = (next(feed.glob(game+"-*.crank.txt")).stem for game in ("skywire","sungrid","ricochet"))
games = {name: b64decode((feed / (name + ".txt")).read_bytes()) for name in (sky, sun, ric)}

proofs = [None, index]
if sky=="skywire-1.crank":
    proofs.append((root / "feed/dev-1.txt").read_bytes())
for sky_receipt in proofs:
    with TemporaryDirectory() as tmp:
        storage = Path(tmp)
        carts = storage / "Cartridges"
        evidence = storage / "Evidence"
        carts.mkdir()
        evidence.mkdir()

        def replay(*args):
            run([module, args[0], hub, *args[1:]], cwd=storage, check=True)

        (carts / sun).write_bytes(games[sun])
        (evidence / sun).write_bytes(index)
        replay("--sungrid-offline")
        save, = (storage / "Saves").glob("*.sav")
        before = save.read_bytes()
        assert int.from_bytes(before[152:156], "little") == 500
        for name in (sky, ric):
            (carts / name).write_bytes(games[name])
        (evidence / ric).write_bytes(index)
        if sky_receipt:
            (evidence / sky).write_bytes(sky_receipt)
        replay("--library", "refill", feed, sky)
        assert {p.name: p.read_bytes() for p in carts.iterdir()} == {sky: games[sky], sun: games[sun]}
        assert {p.name: p.read_bytes() for p in evidence.iterdir()} == {
            sky: sky_receipt or index, sun: index, ric: index
        }
        replay("--library", "reopen", "-", "-")
        assert save.read_bytes() == before
print("Remove all, Skywire then Sungrid without restart, offline BEST 500 passed")
