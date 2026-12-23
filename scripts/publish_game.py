"""Publish reviewed games and their listings in a single fast-forward push."""
import base64
from pathlib import Path
import re
from subprocess import run
import sys
from tempfile import TemporaryDirectory

import cartridge
import feed


def load_catalog(folder):
    path = folder / feed.INDEX
    if not path.exists() and not path.is_symlink():
        path = folder / feed.PREVIOUS
        if not path.exists() and not path.is_symlink():
            path = folder / feed.LEGACY
    if path.is_symlink() or not path.is_file():
        raise ValueError("Missing live catalog")
    index = path.read_bytes()
    games, history = {}, {}
    modern = path.name == feed.INDEX
    for line in index.splitlines()[2:-1]:
        if modern:
            level, ref, listing = line.split(b"|", 2)
        else:
            ref, listing = b"-", line
        name = listing.partition(b"|")[0].decode("ascii")
        if not re.fullmatch(r"[a-z][a-z0-9]{0,14}-[1-9][0-9]{0,3}\.crank", name):
            raise ValueError("Invalid catalog filename")
        ident = name.split("-")[0]
        if ref != b"-":
            if not re.fullmatch(rb"[a-f0-9]{40}", ref) or ident not in games:
                raise ValueError("Invalid history reference")
            history.setdefault(ident, []).append(line)
            continue
        payload = folder / (name + ".txt")
        if payload.is_symlink():
            raise ValueError("Unexpected link")
        wire = payload.read_bytes()
        data = base64.b64decode(wire.removesuffix(b"\n"), validate=True)
        if wire != base64.b64encode(data) + b"\n":
            raise ValueError("Expected canonical base64 with one final newline")
        games[name.split("-")[0]] = (Path(name), data)
    rebuilt = feed.live(games.values(), history) if modern else feed.legacy(games.values())
    if rebuilt[0] != index:
        raise ValueError("Inconsistent catalog or payload")
    return games, history


def read_catalog(folder):
    return load_catalog(folder)[0]


def stage(folder, game, package):
    games, history = load_catalog(folder)
    name, data = package
    old, previous = games.get(game, (None, None))
    same = old == Path(name) and previous == data
    if not same:
        if old and int(old.stem.split("-")[1]) >= int(Path(name).stem.split("-")[1]):
            raise ValueError("Increase the game revision")
        payload = folder / (name + ".txt")
        if payload.is_symlink() or payload.exists():
            raise ValueError("Published filenames are immutable")
        # Only keep a pointer when the new build drops support for a runtime.
        # Older pointers it supersedes disappear even if requirements fall.
        level = cartridge.runtime(data)
        prior = [line for line in history.get(game, []) if int(line[:1]) < level]
        if old and cartridge.runtime(previous) < level:
            ref = run(["git", "rev-parse", "HEAD"], cwd=folder, check=True,
                      capture_output=True, text=True).stdout.strip()
            saved = run(["git", "show", f"{ref}:feed/{old.name}.txt"], cwd=folder,
                        check=True, capture_output=True).stdout
            if saved != base64.b64encode(previous) + b"\n":
                raise ValueError("Previous build must be committed before raising the runtime")
            prior.insert(0, feed.row(old, previous, ref))
        history[game] = prior
        games[game] = (Path(name), data)
    index, files = feed.live(games.values(), history)
    outputs = {feed.INDEX: index}
    # Existing clients have fixed payload paths. 0.18 and 0.19 share a URL.
    for filename, level, limit in ((feed.PREVIOUS, 2, 20), (feed.LEGACY, 1, 6)):
        compatible = [pair for pair in games.values() if cartridge.runtime(pair[1]) <= level]
        # No empty index is valid. Retire a stale generated listing instead
        # of advertising the removed payload to a fixed-path client.
        outputs[filename] = feed.legacy(compatible[:limit])[0] if compatible else None
    if not same:
        outputs[payload.name] = files[payload.name]
    changed = False
    for filename, content in outputs.items():
        target = folder / filename
        if target.is_symlink():
            raise ValueError("Unexpected feed link")
        if content is None:
            if target.exists():
                target.unlink()
                changed = True
        elif not target.exists() or target.read_bytes() != content:
            target.write_bytes(content)
            changed = True
    if old and not same:
        (folder / (old.name + ".txt")).unlink()
    return changed


def publish(*games):
    if not games or len(set(games)) != len(games):
        raise ValueError("Provide unique game IDs")
    with TemporaryDirectory() as tmp:
        packages = {}
        for game in games:
            if not re.fullmatch(r"[a-z][a-z0-9]{0,14}", game):
                raise ValueError("Expected GAME=id")
            name, data = cartridge.build(Path("games") / game, allow_shared=False)
            if name.split("-")[0] != game:
                raise ValueError("Game ID must match its directory")
            candidate = Path(tmp) / name
            candidate.write_bytes(data)
            run(["./build/test-hub", "--check", candidate], check=True)
            packages[game] = (name, data)
        tree = Path(tmp) / "catalog"
        run(["git", "fetch", "origin", "refs/heads/catalog"], check=True)
        run(["git", "worktree", "add", "--detach", tree, "FETCH_HEAD"], check=True)
        try:
            folder = tree / "feed"
            if folder.is_symlink():
                raise ValueError("Unexpected feed link")
            changed = [package[0] for game, package in packages.items()
                       if stage(folder, game, package)]
            if not changed:
                print("Already published")
                return
            run(["git", "add", "-A", "--", "."], cwd=folder, check=True)
            run(["git", "commit", "-m", "Publish " + ", ".join(changed)], cwd=tree, check=True)
            run(["git", "push", "origin", "HEAD:refs/heads/catalog"], cwd=tree, check=True)
        finally:
            run(["git", "worktree", "remove", "--force", tree], check=True)


if __name__ == "__main__":
    publish(*sys.argv[1:])
