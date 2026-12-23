"""Run the two device crash reports independently on guarded update stacks."""
from base64 import b64decode
from pathlib import Path
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory

root = Path.cwd()
hub = Path(argv[1]).resolve() if len(argv)>1 else root / "device/CrankHub.pdx/pdex.so"
feed = Path(argv[2]).resolve() if len(argv)>2 else root / "feed"
name = next(feed.glob("skywire-*.crank.txt")).stem
package = b64decode((feed / (name + ".txt")).read_bytes())
index = (feed / "runtime.txt").read_bytes()
failures = []
for case in ("fresh", "retained", "details"):
    with TemporaryDirectory() as tmp:
        folder = Path(tmp)
        cart = folder / "Cartridges" / name
        proof = folder / "Evidence" / name
        cart.parent.mkdir()
        if case != "fresh":
            proof.parent.mkdir()
            proof.write_bytes(index)
        if case == "details":
            cart.write_bytes(package)
            args = ["stack-details", "-", "-"]
        else:
            args = ["stack-install", feed, name]
        result = run([root / "build/module", "--library", hub, *args], cwd=folder)
        if result.returncode:
            failures.append((case, result.returncode))
            continue
        assert cart.read_bytes() == package and proof.read_bytes() == index
        assert not (folder / "Saves").exists()
        print(f"16 KiB guarded update stack: {case} passed")
assert not failures, failures
