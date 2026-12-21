"""Only committed mock storage survives between the installer and fresh hub."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
from zlib import crc32

root = Path.cwd()
with TemporaryDirectory() as storage:
    carts = Path(storage) / "Cartridges"
    carts.mkdir()
    run(["build/download-test", "--install", storage], check=True)
    run(["build/download-test", "--verify", storage], check=True)
    if sorted(p.name for p in carts.iterdir()) != ["ricochet-1.crank", "skywire-1.crank"]:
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
    print("Docked BEST after restart: Ricochet 100, Skywire 20")
    installed = (carts / "skywire-1.crank").read_bytes()
    # Test confirmation and failure paths against both installed games.
    def manage(case):
        run([root / "build/module", "--manage", root / "device/CrankHub.pdx/pdex.so", case],
            cwd=storage, check=True)

    def files():
        return {p.relative_to(storage): p.read_bytes() for p in Path(storage).rglob("*") if p.is_file()}

    # Same ID, title and revision, but a different valid cartridge stamp.
    replacement = bytearray(installed)
    replacement[64] ^= 1
    replacement[-4:] = crc32(replacement[:-4]).to_bytes(4, "little")
    (Path(storage) / "replacement").write_bytes(replacement)
    original = files()
    for case in ("cancel", "unreadable", "changed", "denied"):
        manage(case)
        assert files() == original, case
    manage("remove")
    held = Path(storage) / "held-package"
    expected = original.copy()
    expected[Path("held-package")] = expected.pop(Path("Cartridges/skywire-1.crank"))
    assert files() == expected
    held.rename(Path(storage) / "held-skywire")
    manage("last")
    assert not list(carts.iterdir()) and scores() == before
    held.rename(carts / "ricochet-1.crank")
    (Path(storage) / "held-skywire").rename(carts / "skywire-1.crank")
    assert files() == original
    print("Menu: keep, cancel, read failure, changed cartridge, denied removal, survivor BEST 100 and last slot passed")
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
        assert [p.name for p in folder.iterdir()] == ["skywire-1.crank"]
    assert (Path(storage) / "Evidence/skywire-1.crank").read_bytes() == (root / "feed/index.txt").read_bytes()
    assert (carts / "skywire-1.crank").read_bytes() == installed
