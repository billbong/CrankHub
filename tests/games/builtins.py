"""Dock both built-ins with no downloads or receipts, then launch offline again."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

root = Path.cwd()
with TemporaryDirectory() as tmp:
    store = Path(tmp)
    (store / "Cartridges").mkdir()
    for case in ("builtin-play", "builtin-resume"):
        run([root / "build/module", "--library", root / "device/CrankHub.pdx/pdex.so",
             case, "-", "-"], cwd=store, check=True)
        records = {p.name.split("-")[-1]: p.read_bytes() for p in (store / "Saves").glob("*.sav")}
        if case == "builtin-play":
            assert int.from_bytes(records["moonshift.sav"][152:156],"little")==70
            assert int.from_bytes(records["blacktide.sav"][152:156],"little")>0
            saved = records
        else:
            assert records == saved
print("Both built-in records survived docking and a cold offline relaunch")
