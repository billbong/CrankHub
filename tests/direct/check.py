"""Temporary direct PDX builds for the two revision-one test fixtures."""
from contextlib import contextmanager
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

fixture = Path(__file__).resolve().parent
root = fixture.parents[1]


def run(*args):
    subprocess.run(args, cwd=root, check=True)


@contextmanager
def proof(game):
    run("make", "check-game", f"GAME={game}")
    package = root / "build" / f"{game}-1.crank"
    payload = package.read_bytes()
    with tempfile.TemporaryDirectory(prefix=f"{game}-", dir=root / "build") as tmp:
        work = Path(tmp)
        source = work / "Source"
        source.mkdir()
        shutil.copy(root / "device/Source/LUA-LICENSE.txt", source)
        (source / "pdxinfo").write_text(
            f"name={game.title()} Replay\nauthor=Bill B.\nbundleID=invalid.example.{game}.replay\n"
        )
        for name in ("main.c", "Makefile"):
            shutil.copy(fixture / name, work)
        shutil.copy(fixture.parent / game / "controls.h", work)
        (work / "package_name.h").write_text(f'#define PACKAGE_NAME "{package.name}"\n')
        (work / "build").mkdir()
        (work / "build/payload.inc").write_text(",".join(map(str, payload)) + "\n")
        run("make", "-C", work, "-j2", "all")
        pdx = work / "DirectProof.pdx"
        module = pdx / "pdex.so"
        for file in (work / "build/pdex.elf", module):
            if payload not in file.read_bytes():
                raise ValueError(f"{game} payload missing from {file.name}")
        if not (pdx / "pdex.bin").read_bytes().startswith(b"Playdate PDX"):
            raise ValueError("Invalid ARM package")
        yield work, module


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("games", nargs="+", choices=("skywire", "ricochet"))
    run_games = parser.parse_args().games
    run("make", "smoke")
    for game in run_games:
        with proof(game) as (work, module):
            run("./build/module", "--" + game, module)
            if game == "skywire":
                run("python3", "tests/skywire/state.py", work)
