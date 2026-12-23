"""Cross the portal twice, restarting the packaged Hub on both sides."""
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory
import json
import struct
import sys
import cartridge
import feed
from publish_game import stage, read_catalog

root = Path.cwd()
hub = root / "device/CrankHub.pdx/pdex.so"
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    if len(sys.argv)>1:
        source = Path(sys.argv[1]).resolve()
    else:
        source = copytree(root / "feed", work / "feed")
        for game in ("undertow","raydash","lantern","relay","lockmere"):
            assert stage(source,game,cartridge.build("games/"+game))
    assert list(read_catalog(source))[7]=="lockmere"
    store = work / "store"
    (store / "Cartridges").mkdir(parents=True)

    def play(case, folder=store, catalog="-", name="-"):
        run([root/"build/module","--library",hub,"lock-"+case,catalog,name],cwd=folder,check=True)

    play("first",store,source,"lockmere-2.crank")
    a, = (store/"Saves").glob("*.sav.a")
    b = a.with_suffix(".b")
    def words(path):
        return struct.unpack_from("<4i",path.read_bytes(),164)
    assert words(a)==(56,152,2,19)
    play("return")
    assert words(b)==(456,152,1,63)
    play("end")
    assert words(a)==(0,0,0,0)
    assert int.from_bytes(a.read_bytes()[152:156],"little")==3<<20 | 1000

    # Produce an earlier layout with the same gameplay through the SDK.
    project=copytree(root/"games/lockmere",work/"project")
    lua=project/"main.lua"
    original=lua.read_text()
    lua.write_text("saveformat(1)\n"+original[original.index("local stone"):].replace(
        "memory(1,x) memory(2,y) memory(3,area)", "memory(1,area) memory(2,x) memory(3,y)"))
    old=copytree(source,work/"old")
    games=read_catalog(old)
    def catalog(folder, packages):
        index,files=feed.live(packages)
        files[feed.INDEX]=index
        for name,data in files.items():
            (folder/name).write_bytes(data)
    name,data=cartridge.build(project)
    games["lockmere"]=(Path(name),data)
    catalog(old,games.values())
    legacy=work/"legacy"
    (legacy/"Cartridges").mkdir(parents=True)
    play("first",legacy,old,name)
    record,=(legacy/"Saves").glob("*.sav.a")
    snapshot=record.read_bytes()
    assert words(record)==(2,56,152,19)
    lua.write_text(original)
    meta=project/"game.json"
    meta.write_text(json.dumps({**json.loads(meta.read_text()),"revision":3}))
    name,data=cartridge.build(project)
    new=work/"new"
    new.mkdir()
    catalog(new,[(Path(name),data)])
    play("upgrade",legacy,new,name)
    backup,=(legacy/"Saves").glob("*.bak")
    assert backup.read_bytes()==snapshot
    assert words(record.with_suffix(".b"))==(56,152,2,19)
    play("return",legacy)
    play("end",legacy)
    assert backup.read_bytes()==snapshot
    print("Lockmere: two crossings, offline returns, 1000 points and verified migration passed")
