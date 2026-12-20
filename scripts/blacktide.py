"""Build one local built-in Blacktide PDX and compare it with the Linux hub."""
from pathlib import Path
from shutil import copy
from subprocess import check_output, run
from tempfile import TemporaryDirectory, mkdtemp

metadata = """name=Blacktide Test
author=Bill B.
bundleID=invalid.example.crankhub.blacktide.test
version=0.0.1
buildNumber=1
"""
with TemporaryDirectory(dir="build", prefix="native-") as tmp:
    work = Path(tmp)
    for name in ("Makefile", "main.c"):
        copy(Path("standalone") / name, work)
    source = work / "Source"
    source.mkdir()
    copy("device/Source/LUA-LICENSE.txt", source)
    (source / "pdxinfo").write_text(metadata)
    run(["make", "-C", work, "DIRECT_BLACKTIDE=1", "all"], check=True)
    pdx = work / "Standalone.pdx"
    if not set(metadata.splitlines()).issubset((pdx / "pdxinfo").read_text().splitlines()):
        raise ValueError("Blacktide test identity mismatch")
    if not (pdx / "pdex.bin").read_bytes().startswith(b"Playdate PDX"):
        raise ValueError("Missing ARM image")
    symbols = check_output(["arm-none-eabi-nm", "--defined-only", work / "build/pdex.elf"], text=True)
    names = {line.split()[-1] for line in symbols.splitlines()}
    if not {"tide_tick", "tide_draw", "wave_start"} <= names or "arcade_draw" in names:
        raise ValueError("Unexpected Blacktide ARM link")
    run(["build/module", "--blacktide", pdx / "pdex.so"], check=True)
    output = Path(mkdtemp(dir="build", prefix="blacktide-")) / "Blacktide.pdx"
    pdx.rename(output)
    print(output)
