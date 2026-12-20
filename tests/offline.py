"""Only committed mock storage survives between the installer and fresh hub."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

root = Path.cwd()
with TemporaryDirectory() as storage:
    carts = Path(storage) / "Cartridges"
    carts.mkdir()
    run(["build/download-test", "--install", storage], check=True)
    if sorted(p.name for p in carts.iterdir()) != ["moonrush-1.crank", "ricochet-1.crank"]:
        raise RuntimeError("Unexpected installation contents")
    run([root / "build/module", "--offline", root / "device/CrankHub.pdx/pdex.so"],
        cwd=storage, check=True)
