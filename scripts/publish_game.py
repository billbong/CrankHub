"""Publish one reviewed game and its listing in a single fast-forward push."""
import base64
from pathlib import Path
import re
from subprocess import run
import sys
from tempfile import TemporaryDirectory

import cartridge
import feed


def read_catalog(folder):
    path = folder / feed.INDEX
    if not path.exists() and not path.is_symlink():
        path = folder / feed.LEGACY  # First publication from a pre-0.20 branch.
    if path.is_symlink() or not path.is_file():
        raise ValueError("Missing live catalog")
    index = path.read_bytes()
    games = {}
    for line in index.splitlines()[2:-1]:
        name = line.partition(b"|")[0].decode("ascii")
        if not re.fullmatch(r"[a-z][a-z0-9]{0,14}-[1-9][0-9]{0,3}\.crank", name):
            raise ValueError("Invalid catalog filename")
        payload = folder / (name + ".txt")
        if payload.is_symlink():
            raise ValueError("Unexpected link")
        data = base64.b64decode(payload.read_bytes().removesuffix(b"\n"), validate=True)
        games[name.split("-")[0]] = (Path(name), data)
    if feed.live(games.values())[0] != index:
        raise ValueError("Inconsistent catalog or payload")
    return games


def stage(folder, game, package):
    games = read_catalog(folder)
    name, data = package
    old, previous = games.get(game, (None, None))
    same = old == Path(name) and previous == data
    if not same:
        if old and int(old.stem.split("-")[1]) >= int(Path(name).stem.split("-")[1]):
            raise ValueError("Increase the game revision")
        payload = folder / (name + ".txt")
        if payload.is_symlink() or payload.exists():
            raise ValueError("Published filenames are immutable")
        games[game] = (Path(name), data)
    index, files = feed.live(games.values())
    # Keep 0.18 and 0.19 on a compatible window of the same revisions.
    outputs = {feed.INDEX: index, feed.LEGACY: feed.live(list(games.values())[:6])[0]}
    if not same:
        outputs[payload.name] = files[payload.name]
    changed = False
    for filename, content in outputs.items():
        target = folder / filename
        if target.is_symlink():
            raise ValueError("Unexpected feed link")
        if not target.exists() or target.read_bytes() != content:
            target.write_bytes(content)
            changed = True
    if old and not same:
        (folder / (old.name + ".txt")).unlink()
    return changed


def publish(game):
    if not re.fullmatch(r"[a-z][a-z0-9]{0,14}", game):
        raise ValueError("Expected GAME=id")
    package = cartridge.build(Path("games") / game, allow_shared=False)
    name, data = package
    if name.split("-")[0] != game:
        raise ValueError("Game ID must match its directory")
    with TemporaryDirectory() as tmp:
        candidate = Path(tmp) / name
        candidate.write_bytes(data)
        run(["./build/test-hub", "--check", candidate], check=True)
        tree = Path(tmp) / "catalog"
        run(["git", "fetch", "origin", "refs/heads/catalog"], check=True)
        run(["git", "worktree", "add", "--detach", tree, "FETCH_HEAD"], check=True)
        try:
            folder = tree / "feed"
            if folder.is_symlink():
                raise ValueError("Unexpected feed link")
            if not stage(folder, game, package):
                print(name, "already published")
                return
            run(["git", "add", "-A", "--", "."], cwd=folder, check=True)
            run(["git", "commit", "-m", "Publish " + name], cwd=tree, check=True)
            run(["git", "push", "origin", "HEAD:refs/heads/catalog"], cwd=tree, check=True)
        finally:
            run(["git", "worktree", "remove", "--force", tree], check=True)


if __name__ == "__main__":
    publish(sys.argv[1])
