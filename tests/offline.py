"""Only committed mock storage survives between the installer and fresh hub."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

root = Path.cwd()
with TemporaryDirectory() as storage:
    carts = Path(storage) / "Cartridges"
    carts.mkdir()
    run(["build/download-test", "--install", storage], check=True)
    run(["build/download-test", "--verify", storage], check=True)
    if sorted(p.name for p in carts.iterdir()) != ["moonrush-1.crank", "ricochet-1.crank"]:
        raise RuntimeError("Unexpected installation contents")
    run([root / "build/module", "--offline", root / "device/CrankHub.pdx/pdex.so"],
        cwd=storage, check=True)
    def scores():
        return {p.name: p.read_bytes() for p in (Path(storage) / "Saves").glob("*.sav")}

    before = scores()
    assert len(before) == 2
    run([root / "build/module", "--records", root / "device/CrankHub.pdx/pdex.so"],
        cwd=storage, check=True)
    assert scores() == before
    print("Docked BEST after restart: Ricochet 100, Moonrush 10")
    installed = (carts / "moonrush-1.crank").read_bytes()
    # Legacy installations still play with no evidence directory.
    (Path(storage) / "Evidence").rename(Path(storage) / "held")
    run([root / "build/module", "--offline", root / "device/CrankHub.pdx/pdex.so"],
        cwd=storage, check=True)
    assert scores() == before

with TemporaryDirectory() as storage:
    carts = Path(storage) / "Cartridges"
    carts.mkdir()
    run(["build/download-test", "--short-proof", storage], check=True)
    for folder in (carts, Path(storage) / "Evidence"):
        assert [p.name for p in folder.iterdir()] == ["moonrush-1.crank"]
    assert (Path(storage) / "Evidence/moonrush-1.crank").read_bytes() == (root / "feed/index.txt").read_bytes()
    assert (carts / "moonrush-1.crank").read_bytes() == installed
