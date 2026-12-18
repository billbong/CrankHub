"""Stage a static, unsigned catalog for local development. No server is started."""
import argparse
import hashlib
import json
from pathlib import Path
from cartridge import HEADER, products


def files():
    games = []
    for path, data in products():
        _, api, _, _, revision, game, title, hint = HEADER.unpack_from(data)
        games.append({
            "id": game.rstrip(b"\0").decode(), "revision": revision, "api": api,
            "title": title.rstrip(b"\0").decode(), "hint": hint.rstrip(b"\0").decode(),
            "file": path.name, "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(),
        })
        yield path.name, data
    index = {"format": 1, "games": games}
    yield "catalog.json", (json.dumps(index, indent=2) + "\n").encode()


def stage(root):
    root.mkdir(exist_ok=True, parents=True)
    for name, data in files():
        path = root / name
        path.write_bytes(data)
        print(path)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=Path("build/catalog"))
    stage(parser.parse_args().out)
