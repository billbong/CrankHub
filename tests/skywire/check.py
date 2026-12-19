"""Opt-in Linux replay of the packaged hub and a temporary direct Skywire PDX."""
from pathlib import Path
import shutil
import subprocess
import tempfile

fixture = Path(__file__).resolve().parent
root = fixture.parents[1]


def run(*args):
    subprocess.run(args, cwd=root, check=True)


run("make", "smoke")
run("make", "check-game", "GAME=skywire")
payload = (root / "build/skywire-1.crank").read_bytes()
with tempfile.TemporaryDirectory(prefix="skywire-", dir=root / "build") as tmp:
    work = Path(tmp)
    source = work / "Source"
    source.mkdir()
    shutil.copy(root / "device/Source/LUA-LICENSE.txt", source)
    (source / "pdxinfo").write_text(
        "name=Skywire Replay\nauthor=Bill B.\nbundleID=invalid.example.skywire.replay\n"
    )
    for name in ("main.c", "Makefile"):
        shutil.copy(fixture / name, work)
    (work / "build").mkdir()
    (work / "build/payload.inc").write_text(",".join(map(str, payload)) + "\n")
    run("make", "-C", work, "-j2", "all")
    pdx = work / "SkywireProof.pdx"
    module = pdx / "pdex.so"
    for file in (work / "build/pdex.elf", module):
        if payload not in file.read_bytes():
            raise ValueError(f"Skywire payload missing from {file.name}")
    if not (pdx / "pdex.bin").read_bytes().startswith(b"Playdate PDX"):
        raise ValueError("Invalid ARM package")
    run("./build/module", "--skywire", module)

    # Reuse both SDK source lists and generated includes without replacing either PDX.
    for directory, output in ((root / "device", "hub.so"), (work, "direct.so")):
        run("make", "-C", directory, "-f", "Makefile", "-f", fixture / "state.mk",
            "state-module", f"PROBE={fixture / 'state.c'}", f"OUTPUT={work / output}")
    run("./build/module", "--skywire-state", work / "hub.so", work / "direct.so")
