"""Run the Hub against a disposable catalog with a future runtime."""
from hashlib import sha512
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory
from zlib import crc32
import json

import cartridge
import feed
from publish_game import stage

root = Path.cwd()
hub = root / "device/CrankHub.pdx/pdex.so"
module = root / "build/module"
with TemporaryDirectory() as temp:
    work = Path(temp)
    folder = work / "feed"
    folder.mkdir()
    project = copytree(root / "games/ricochet", work / "ricochet")

    def build(rev, level):
        meta = project / "game.json"
        meta.write_text(json.dumps({**json.loads(meta.read_text()), "revision": rev, "runtime": level}))
        name, data = cartridge.build(project)
        return Path(name), data

    def git(*args):
        return run(["git", *args], cwd=work, check=True, capture_output=True).stdout

    def commit():
        git("add", "feed")
        git("commit", "-m", "Publish fixture")
        return git("rev-parse", "HEAD").decode().strip()

    def play(directory, flag, *args):
        run([module, flag, hub, *args], cwd=directory, check=True)

    git("init", "-q")
    git("config", "user.name", "Fixture")
    git("config", "user.email", "fixture@example.invalid")
    old, second = build(1, 1), build(2, 2)
    index, files = feed.live([old])
    (folder / feed.INDEX).write_bytes(index)
    for path, data in files.items():
        (folder / path).write_bytes(data)
    first = commit()
    assert stage(folder, "ricochet", (second[0].name, second[1]))
    ref = commit()
    # Model a future Hub publishing another, incompatible revision.
    name, data = build(10, 2)
    body = data[:-4].replace(b"CrankHub runtime 2", b"CrankHub runtime 6")
    future = body + crc32(body).to_bytes(4, "little")
    assert stage(folder, "ricochet", (name.name, future))
    current = (folder / feed.INDEX).read_bytes()
    assert first.encode() in current and ref.encode() in current
    assert [p.name for p in folder.glob("*.crank.txt")] == [name.name + ".txt"]
    # No supported games remain in either older feed. Do not retain dead links.
    assert not (folder / feed.LEGACY).exists()
    assert not (folder / feed.PREVIOUS).exists()
    # The HTTP mock enforces the expected immutable path for the fallback.
    archive = work / "archive"
    archive.mkdir()
    (archive / (second[0].name + ".txt")).write_bytes(git("show", ref + ":feed/" + second[0].name + ".txt"))
    blocked = work / "blocked"
    blocked.mkdir()
    (blocked / feed.INDEX).write_bytes(feed.live([(name, future)])[0])
    empty = work / "empty"
    (empty / "Cartridges").mkdir(parents=True)
    # Recompute the checksum so these exercise structural validation.
    invalid = work / "invalid"
    invalid.mkdir()
    body = current[:-129]
    for bad in (body.replace(ref.encode(), b"/" * 40),
                body.replace(b"2|" + ref.encode(), b"6|" + ref.encode()),
                body.replace(b"ricochet-2.", b"ricochet-11."),
                body.replace(b"ricochet-2.", b"other-2.")):
        assert body != bad
        (invalid / feed.INDEX).write_bytes(bad + sha512(bad).hexdigest().encode() + b"\n")
        play(empty, "--catalog", invalid, "modified")
    play(empty, "--catalog", blocked, "blocked")
    assert not list((empty / "Cartridges").iterdir()) and not (empty / "Evidence").exists()
    saved = work / "saved"
    copytree(empty, saved)
    (saved / "Cartridges" / old[0]).write_bytes(old[1])
    (saved / "Evidence").mkdir()
    (saved / "Evidence" / old[0]).write_bytes(index)
    play(saved, "--revision", "first")
    save, = (saved / "Saves").glob("*.sav")
    original = save.read_bytes()
    play(saved, "--catalog", blocked, "blocked")
    play(saved, "--revision", "recovered")
    assert save.read_bytes() == original
    damaged = copytree(saved, work / "damaged")
    broken = original[:152] + bytes([original[152] ^ 1]) + original[153:]
    (damaged / "Saves" / save.name).write_bytes(broken)
    for directory in (empty, saved, damaged):
        play(directory, "--catalog", folder, "backup-fail" if directory == damaged else "fallback", ref)
        assert {p.name: p.read_bytes() for p in (directory / "Cartridges").iterdir()} == {second[0].name: second[1]}
        assert (directory / "Evidence" / second[0]).read_bytes() == current
    play(saved, "--revision", "replaced")
    assert int.from_bytes(save.read_bytes()[84:88], "little") == 2
    assert int.from_bytes(save.read_bytes()[152:156], "little") == 100
    backup = damaged / "Saves" / (save.name + ".0001.bak")
    active = damaged / "Saves" / save.name
    assert active.read_bytes() == broken and not backup.exists()
    play(damaged, "--catalog", folder, "recover-old")
    assert backup.read_bytes() == broken and active.read_bytes()[152:156] == bytes(4)
    assert int.from_bytes(active.read_bytes()[84:88], "little") == 2
    # Returning to runtime 1 makes all historical pointers redundant.
    restored = build(11, 1)
    assert stage(folder, "ricochet", (restored[0].name, restored[1]))
    assert (folder / feed.INDEX).read_bytes() == feed.live([restored])[0]
    print("Dismissed upgrade, blocked R10, fetched R2 from Git history, retained BEST 100 and backed up damaged R1")
