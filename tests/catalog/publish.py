"""Publish into a disposable local remote without touching the user's branches."""
from pathlib import Path
import json
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

import feed
from publish_game import read_catalog

root = Path.cwd()
with TemporaryDirectory() as tmp:
    repo = Path(tmp) / "project"
    remote = Path(tmp) / "origin.git"
    run(["git", "init", "-q", "-b", "catalog", repo], check=True)

    def git(*args):
        return run(["git", *args], cwd=repo, check=True, capture_output=True).stdout

    git("config", "user.name", "Test")
    git("config", "user.email", "test@example.invalid")
    copytree("feed", repo / "feed")
    git("add", "feed")
    git("commit", "-m", "Seed")
    git("clone", "--bare", ".", remote)
    git("remote", "add", "origin", remote)
    git("switch", "-c", "main")
    for item in ("Makefile", "scripts", "tests", "build"):
        (repo / item).symlink_to(root / item)
    game = copytree("games/beacon", repo / "games/beacon")

    def publish(success=True):
        result = run(["make", "-o", "build/test-hub", "publish-game", "GAME=beacon"],
                     cwd=repo, capture_output=True)
        assert (result.returncode == 0) == success, result.stderr
        git("fetch", "origin", "catalog")
        return git("rev-parse", "FETCH_HEAD")

    first = publish()
    assert publish() == first
    with (game / "main.lua").open("a") as source:
        source.write("\n-- updated\n")
    assert publish(False) == first
    manifest = game / "game.json"
    manifest.write_text(json.dumps({**json.loads(manifest.read_text()), "revision": 2}))
    assert publish() != first
    out = Path(tmp) / "checkout"
    git("clone", remote, out)
    folder = out / "feed"
    items = read_catalog(folder)
    assert list(items) == ["skywire", "ricochet", "sungrid", "beacon"]
    assert items["beacon"][0].name == "beacon-2.crank"
    assert (folder / "beacon-1.crank.txt").exists()
    for path in Path("feed").glob("*.txt"):
        if path.name != feed.INDEX:
            assert (folder / path.name).read_bytes() == path.read_bytes()
    print("Catalog publish, repeat, revision conflict, upgrade and retained files passed")
