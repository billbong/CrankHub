"""Replay the live catalog and exercise Sungrid in a fresh offline Hub."""
from hashlib import sha512
from pathlib import Path
from subprocess import run
from argparse import ArgumentParser
from tempfile import TemporaryDirectory

root = Path.cwd()
cli = ArgumentParser(description=__doc__)
cli.add_argument("feed", nargs="?", type=Path, default=None)
args = cli.parse_args()
if args.feed is None:
    from shutil import copytree
    import cartridge
    from publish_game import stage
    temporary = TemporaryDirectory()
    feed = copytree(root / "feed", Path(temporary.name) / "feed")
    assert stage(feed,"sungrid",cartridge.build("games/sungrid"))
else:
    feed = args.feed.resolve()
hub = root / "device/CrankHub.pdx/pdex.so"
module = root / "build/module"
name = "sungrid-2.crank"
package = (root / "build/local/sungrid" / name).read_bytes()
index = (feed / "runtime.txt").read_bytes()
row = f"{name}|SUNGRID|{len(package)}|{sha512(package).hexdigest()}\n".encode()

with TemporaryDirectory() as tmp:
    storage = Path(tmp)
    carts = storage / "Cartridges"
    carts.mkdir()

    def replay(*args):
        run([module, args[0], hub, *args[1:]], cwd=storage, check=True)

    assert row in index
    invalid = storage / "invalid"
    invalid.mkdir()
    (invalid / "runtime.txt").write_bytes(index.replace(row, b""))
    replay("--catalog", invalid, "modified")
    assert not list(carts.iterdir()) and not (storage / "Evidence").exists()

    replay("--public", feed, name)
    assert (carts / name).read_bytes() == package
    assert (storage / "Evidence" / name).read_bytes() == index
    replay("--sungrid-offline")
    save, = (storage / "Saves").glob("*.sav")
    assert int.from_bytes(save.read_bytes()[152:156], "little") == 500
    assert (carts / name).read_bytes() == package
    print("Sungrid installed through Downloads, reopened offline and saved 500")
