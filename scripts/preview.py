"""Replay bounded controls against both temporary builds of a trusted Lua project."""
from pathlib import Path
import re
import subprocess
import sys
from tempfile import mkdtemp

from game import ROOT, build_game


def preview(game, sequence):
    steps = sequence.split()
    if not 1 <= len(steps) <= 8:
        raise ValueError("Expected 1 to 8 steps")
    for i, step in enumerate(steps):
        match = re.fullmatch(r"([0-9]{1,3}):([0-9]{1,3}):(-|[UDLRA]{1,5}|B)", step)
        if not match:
            raise ValueError("Use ticks:degrees:buttons, e.g. 10:90:RA")
        ticks, angle, keys = match.groups()
        if not 1 <= int(ticks) <= 150 or int(angle) >= 360 or len(set(keys)) != len(keys):
            raise ValueError(f"Invalid ticks, angle or repeated buttons in {step}")
        if keys == "B" and (i != len(steps)-1 or int(ticks) != 1):
            raise ValueError("B is only supported as a final single tick")

    with build_game(game, local=True) as (_, cart, pdx):
        out = Path(mkdtemp(prefix=f"preview-{game}-", dir=ROOT / "build"))
        with (out / "events.txt").open("w") as log:
            for source, module in [(cart, ROOT / "device/CrankHub.pdx/pdex.so"), ("-", pdx / "pdex.so")]:
                result = subprocess.run([ROOT / "build/module", "--preview", source, module, *steps],
                                        cwd=out, check=True, stdout=subprocess.PIPE, text=True)
                log.write(result.stdout)
                print(result.stdout, end="")
    return out


if __name__ == "__main__":
    print(preview(sys.argv[1], sys.argv[2]))
