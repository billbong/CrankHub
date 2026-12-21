"""Replay a signed feed snapshot and exercise Sungrid in a fresh offline Hub."""
from hashlib import sha512
from pathlib import Path
from subprocess import run
from argparse import ArgumentParser
from tempfile import TemporaryDirectory

root = Path.cwd()
cli = ArgumentParser(description=__doc__)
cli.add_argument("feed", nargs="?", type=Path, default=Path("feed"))
cli.add_argument("--require-signed", action="store_true")
args = cli.parse_args()
feed = args.feed.resolve()
hub = root / "device/CrankHub.pdx/pdex.so"
module = root / "build/module"
name = "sungrid-1.crank"
package = (root / "build/local/sungrid" / name).read_bytes()
index = (feed / "index.txt").read_bytes()
row = f"{name}|SUNGRID|{len(package)}|{sha512(package).hexdigest()}\n".encode()

with TemporaryDirectory() as tmp:
    storage = Path(tmp)
    carts = storage / "Cartridges"
    carts.mkdir()

    def replay(*args):
        run([module, args[0], hub, *args[1:]], cwd=storage, check=True)

    # A new row needs a new authorized signature. Never change the pin.
    invalid = storage / "invalid"
    invalid.mkdir()
    (invalid / "index.txt").write_bytes(index + row if row not in index else index.replace(row, b""))
    replay("--catalog", invalid, "unsigned")
    assert not list(carts.iterdir()) and not (storage / "Evidence").exists()

    if row in index:
        replay("--public", feed, name)
        assert (carts / name).read_bytes() == package
        assert (storage / "Evidence" / name).read_bytes() == index
        print("Signed Sungrid installed and launched through Downloads")
    else:
        if args.require_signed:
            raise SystemExit("Signed Sungrid row missing or different from local build")
        assert name.encode() not in index
        replay("--public", feed, "ricochet-1.crank")
        replay("--revision", "first")
        # Keep the existing download separate from the local USB simulation.
        storage = storage / "usb"
        carts = storage / "Cartridges"
        carts.mkdir(parents=True)
        (carts / name).write_bytes(package)
        print("Signed Ricochet only. Sungrid uses local USB storage, publication pending.")
    replay("--sungrid-offline")
    assert (carts / name).read_bytes() == package
