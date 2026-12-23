"""Replay all shipped games under the same instrumented session loop."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

from cartridge import build

with TemporaryDirectory() as tmp:
    paths = []
    for game in ("skywire", "ricochet", "sungrid", "undertow", "raydash", "lantern", "relay", "lockmere"):
        name, data = build(Path("games") / game, allow_shared=False)
        path = Path(tmp) / name
        path.write_bytes(data)
        paths.append(path)
    run(["build/hub-sanitize", "--mixed", *paths], check=True)
    run(["build/hub-sanitize", "--endurance", *paths], check=True)
