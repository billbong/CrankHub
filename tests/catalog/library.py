"""Drive a full library and catalog through the packaged Hub's SDK callbacks."""
import json
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

import cartridge
import feed

root = Path.cwd()
module = root / "build/module"
hub = root / "device/CrankHub.pdx/pdex.so"

with TemporaryDirectory() as tmp:
    work = Path(tmp)
    project = work / "project"
    project.mkdir()
    (project / "cover.txt").write_text((".#" * 16 + "\n") * 16)

    def probe(i, revision):
        meta = dict(id=f"probe{i:02}", revision=revision, title="PROBE", hint="PRESS A")
        (project / "game.json").write_text(json.dumps(meta))
        (project / "main.lua").write_text(f"""
local score = 0
return function(angle, pressed)
    if pressed then score = 70 end
    return 0, 0, score
end, function()
    label(10,10,"P{i:02}",2)
    digits(10,30,{revision},4,2)
end
""")
        name, data = cartridge.build(project)
        return Path(name), data

    def catalog(name, games):
        folder = work / name
        folder.mkdir()
        index, files = feed.live(games)
        files[feed.INDEX] = index
        for filename, data in files.items():
            (folder / filename).write_bytes(data)
        return folder, games[-1][0]

    games = [probe(i, 1) for i in range(19)]
    old, new = probe(19, 2), probe(19, 10)
    initial = catalog("first", [*games, old])
    update = catalog("next", [*games, new])
    extra = catalog("extra", [probe(20, 1)])
    assert (initial[0] / feed.INDEX).stat().st_size > 2048

    storage = work / "storage"
    carts = storage / "Cartridges"
    carts.mkdir(parents=True)
    for path, data in reversed(games):
        (carts / path).write_bytes(data)

    def play(case, source=("-", "-"), directory=storage):
        result = run([module, "--library", hub, case, *source], cwd=directory)
        assert result.returncode == (42 if case in ("cut", "save-cut") else 0), case

    def usage(count):
        used = sum(p.stat().st_size for p in carts.iterdir())
        line = f"GAMES {used // 1024} KIB / 32 MIB    SLOTS {count} / 20"
        run([module, "--usage", hub, line], cwd=storage, check=True)

    def content():
        return {p.name: p.read_bytes() for p in carts.iterdir()}

    bulk = work / "bulk"
    (bulk / "Cartridges").mkdir(parents=True)
    titles = [*games, old]
    order = [0, 1, 7, 2, 3, *(i for i in range(3, 20) if i != 7)]
    play("multi", (initial[0], ",".join(titles[i][0].name for i in order)), bulk)
    for name, data in titles:
        assert (bulk / "Cartridges" / name).read_bytes() == data
        assert (bulk / "Evidence" / name).read_bytes() == (initial[0] / feed.INDEX).read_bytes()

    play("first", initial)
    usage(20)
    assert (carts / old[0]).read_bytes() == old[1]
    save, = (storage / "Saves").glob("*.sav")
    original = save.read_bytes()
    assert int.from_bytes(original[152:156], "little") == 70
    play("old")
    before = content()
    play("full", extra)
    assert content() == before and save.read_bytes() == original
    play("middle", directory=copytree(storage, work / "middle"))
    print("20 games, four pages, crank wrap, middle removal and slot 21 refusal passed")

    # Stop the process after the receipt rename and before the package rename.
    play("cut", update)
    assert (carts / ".crankhub.part").read_bytes() == new[1]
    assert (storage / "Evidence" / new[0]).read_bytes() == (update[0] / feed.INDEX).read_bytes()
    play("old")
    assert save.read_bytes() == original and (carts / old[0]).read_bytes() == old[1]
    play("deny", update, copytree(storage, work / "denied"))
    interrupted = copytree(storage, work / "no-replace")
    play("save-cut", update, interrupted)
    record = interrupted / "Saves" / save.name
    undo = record.with_suffix(".sav.undo")
    assert not record.exists() and undo.read_bytes() == original
    play("restart-save", directory=interrupted)
    assert not undo.exists() and int.from_bytes(record.read_bytes()[84:88], "little") == 10
    assert int.from_bytes(record.read_bytes()[152:156], "little") == 70
    print("Legacy progress survived interrupted no-replace migration and resumed offline")
    play("retry", update)
    expected = {p.name: data for p, data in [*games, new]}
    assert content() == expected
    migrated = save.read_bytes()
    assert int.from_bytes(migrated[84:88], "little") == 10
    play("all")
    play("stale", initial)
    assert content() == expected and save.read_bytes() == migrated
    print("Update at capacity, interrupted commit, offline BEST 70, retry and blocked downgrade passed")

    # Model a legacy USB duplicate. Revision 10 must win over 2 in every order.
    (carts / old[0]).write_bytes(old[1])
    usage(20)
    play("all")
    play("remove")
    usage(19)
    assert content() == {p.name: data for p, data in games} and save.read_bytes() == migrated
    play("reinstall", update)
    play("all")
    assert content() == expected and save.read_bytes() == migrated
    print("One cabinet per ID, newest launch, grouped removal, reinstall and offline BEST 70 passed")
