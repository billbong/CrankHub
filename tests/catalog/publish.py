"""Publish into a disposable local remote without touching the user's branches."""
from pathlib import Path
import json
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

import cartridge
import feed
from publish_game import read_catalog, stage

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
    (repo / "feed" / feed.INDEX).unlink()  # Start at the older six-game format.
    (repo / "feed" / feed.PREVIOUS).unlink()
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
    payload = folder / "beacon-2.crank.txt"
    raw = payload.read_bytes()
    payload.write_bytes(raw[:-1])
    try:
        read_catalog(folder)
    except ValueError:
        pass
    else:
        raise AssertionError("Publisher accepted a payload the Hub cannot decode")
    payload.write_bytes(raw)
    assert not (folder / "beacon-1.crank.txt").exists()
    assert git("show", first.strip().decode() + ":feed/beacon-1.crank.txt")
    assert (folder / feed.LEGACY).read_bytes() == (folder / feed.PREVIOUS).read_bytes()
    for path in Path("feed").glob("*.txt"):
        if path.name not in (feed.INDEX, feed.PREVIOUS, feed.LEGACY):
            assert (folder / path.name).read_bytes() == path.read_bytes()
    for number in range(5, 21):
        ident = f"game{number}"
        manifest.write_text(json.dumps({**json.loads(manifest.read_text()), "id": ident}))
        assert stage(folder, ident, cartridge.build(game))
    items = read_catalog(folder)
    assert len(items) == 20
    assert (folder / feed.LEGACY).read_bytes() == feed.legacy(list(items.values())[:6])[0]
    assert len((folder / feed.LEGACY).read_bytes()) <= 1400
    manifest.write_text(json.dumps({**json.loads(manifest.read_text()), "id": "extra"}))
    try:
        stage(folder, "extra", cartridge.build(game))
    except ValueError:
        assert read_catalog(folder) == items and not (folder / "extra-2.crank.txt").exists()
    else:
        raise AssertionError("Accepted game 21")
    print("Catalog migration, idempotence, latest-only revision, 20 games and six-game compatibility passed")
    for game_id in ("skywire", "ricochet"):
        copytree(root / "games" / game_id, repo / "games" / game_id)
    before = git("rev-parse","FETCH_HEAD")
    run(["python3","scripts/publish_game.py","skywire","ricochet"],cwd=repo,check=True)
    git("fetch","origin","catalog")
    assert git("rev-parse","FETCH_HEAD^")==before
    for game_id in ("skywire","ricochet"):
        assert git("show",f"FETCH_HEAD:feed/{game_id}-2.crank.txt")
