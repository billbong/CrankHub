"""Read-only Lua state replay."""
from pathlib import Path
import subprocess
import sys

fixture = Path(__file__).resolve().parent
root = fixture.parents[1]


def run(*args):
    subprocess.run(args, cwd=root, check=True)


work = Path(sys.argv[1])


# Reuse both SDK source lists and generated includes without replacing either PDX.
for directory, output in ((root / "device", "hub.so"), (work, "direct.so")):
    run("make", "-C", directory, "-f", "Makefile", "-f", fixture / "state.mk",
        "state-module", f"PROBE={fixture / 'state.c'}", f"OUTPUT={work / output}")
run("./build/module", f"--{sys.argv[2]}-state", work / "hub.so", work / "direct.so")
