"""Exercise temporary standalone builds without changing retained local outputs."""
import argparse
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "scripts"))
from game import GAMES, build_game, _build_project


def run(*args):
    subprocess.run(args, cwd=root, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("games", nargs="+", choices=GAMES)
    games = parser.parse_args().games
    run("make", "smoke")
    if games == ["ricochet", "skywire"]:
        with _build_project(root / "tests/games/tempo") as (_, package, pdx):
            assert package.read_bytes() == (root / "build" / package.name).read_bytes()
            run("./build/module", "--tempo", pdx / "pdex.so")
    for game in games:
        if game == "starter":
            run("make", "check-starter")
        else:
            run("make", "check-game", f"GAME={game}")
        with build_game(game) as (work, package, pdx):
            if package.read_bytes() != (root / "build" / package.name).read_bytes():
                raise ValueError("Checked and standalone cartridge bytes differ")
            run("./build/module", "--" + game, pdx / "pdex.so")
            if game in ("skywire", "ricochet"):
                run("python3", "tests/direct/state.py", work, game)
