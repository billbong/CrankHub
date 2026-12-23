"""Reopen independent temporary Playdate data folders after every checkpoint."""
from pathlib import Path
from shutil import copytree
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory
import json
import struct
import cartridge
import feed
from publish_game import stage, read_catalog

root = Path.cwd()
hub = root / "device/CrankHub.pdx/pdex.so"
module = root / "build/module"
name, data = cartridge.build("games/lantern", allow_shared=False)
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    if len(argv) > 1:
        source = Path(argv[1]).resolve()
    else:
        source = copytree(root / "feed", work / "feed")
        for game in ("undertow", "raydash", "lantern"):
            assert stage(source, game, cartridge.build("games/" + game))
    assert list(read_catalog(source))[5] == "lantern"
    assert not stage(copytree(source, work / "repeat"), "lantern", (name, data))
    for old in (feed.PREVIOUS, feed.LEGACY):
        assert name.encode() not in (source / old).read_bytes()
    store = work / "data"
    (store / "Cartridges").mkdir(parents=True)

    def play(case, path=store, catalog="-", payload="-"):
        result = run([module, "--library", hub, case, catalog, payload], cwd=path)
        assert result.returncode == (42 if case == "lamp-cut" else 0), case

    play("lamp", store, source, name)
    assert (store / "Cartridges" / name).read_bytes() == data
    assert (store / "Evidence" / name).read_bytes() == (source / feed.INDEX).read_bytes()
    a, = (store / "Saves").glob("*.sav.a")
    b = a.with_suffix(".b")
    first = a.read_bytes()
    assert len(first) == 424 and struct.unpack_from("<6I",first,156) == (1,1,392,152,2,1)
    play("lamp-next")
    second = b.read_bytes()
    assert a.read_bytes() == first
    assert struct.unpack_from("<6I",second,156) == (1,2,600,328,3,1)
    mixed = copytree(store, work / "mixed")
    def records():
        return {p.name: p.read_bytes() for p in (mixed / "Saves").iterdir()}
    before = records()
    play("stack-mixed", mixed, source, read_catalog(source)["skywire"][0])
    assert records() == before
    assert (mixed / "Evidence" / name).read_bytes() == (store / "Evidence" / name).read_bytes()
    print("16 KiB update stack: Skywire install, 32 alternating details, both Lantern saves unchanged")
    for fault in ("lamp-cut", "lamp-full"):
        path = copytree(store, work / fault)
        play(fault, path)
        assert (path / "Saves" / b.name).read_bytes() == second
        play("lamp-move", path)
        play("lamp-end", path)
    play("lamp-move")
    third = a.read_bytes()
    assert struct.unpack_from("<6I",third,156) == (1,3,460,328,3,1)
    assert b.read_bytes() == second
    repair = copytree(store, work / "repair")
    damaged = third[:164] + bytes([third[164] ^ 1]) + third[165:]
    (repair / "Saves" / a.name).write_bytes(damaged)
    play("lamp-repair", repair)
    backup, = (repair / "Saves").glob("*.bak")
    assert backup.read_bytes() == damaged

    upgrade = copytree(store, work / "upgrade")
    project = copytree(root / "games/lantern", work / "project")
    meta = project / "game.json"
    meta.write_text(json.dumps({**json.loads(meta.read_text()), "revision": 3}))
    lua = project / "main.lua"
    lua.write_text(lua.read_text().replace("saveformat(1)", "saveformat(2)"))
    fresh = work / "new"
    fresh.mkdir()
    next_name, payload = cartridge.build(project)
    index, files = feed.live([(Path(next_name), payload)])
    (fresh / feed.INDEX).write_bytes(index)
    for file, content in files.items():
        (fresh / file).write_bytes(content)
    play("lamp-upgrade", upgrade, fresh, next_name)
    backup, = (upgrade / "Saves").glob("*.bak")
    assert backup.read_bytes() == third
    play("lamp-end")
    assert int.from_bytes(b.read_bytes()[152:156],"little") == (3 << 20) + 1000
    print("Lantern: row six, reinstall, offline cargo and position, failed writes, cut, rollback and format upgrade passed")
