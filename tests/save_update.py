"""Install two locally signed Ricochet revisions in a disposable SDK mock."""
import json
import os
from pathlib import Path
from shutil import copy, copytree, ignore_patterns
from subprocess import run
from tempfile import TemporaryDirectory
from unittest.mock import patch

import cartridge
import feed


root = Path.cwd()
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    for name in ("games", "third_party", "scripts"):
        (work / name).symlink_to(root / name)
    src = copytree("src", work / "src", ignore=ignore_patterns("feed_key.inc"))
    device = work / "device"
    (device / "Source").mkdir(parents=True)
    for pattern in ("*.c", "*.h", "Makefile"):
        for path in Path("device").glob(pattern):
            copy(path, device)
    copy("device/Source/pdxinfo", device / "Source")
    project = copytree("games/ricochet", work / "ricochet")
    key = work / "fixture.pem"
    feed.openssl("genpkey", "-algorithm", "Ed25519", "-out", key)
    packages = {}
    for rev in (1, 2):
        manifest = project / "game.json"
        meta = json.loads(manifest.read_text())
        meta["revision"] = rev
        manifest.write_text(json.dumps(meta))
        name, data = cartridge.build(project, allow_shared=False)
        packages[rev] = name
        with patch.object(feed, "products", return_value=[(Path(name), data)]):
            files, pin = feed.assemble(key)
        folder = work / str(rev) / "feed"
        folder.mkdir(parents=True)
        for filename, payload in files.items():
            (folder / filename).write_bytes(payload)

    # The temporary verifier and simulator use only the fixture public pin.
    (src / "feed_key.inc").write_text(pin)
    run(["make", "-s", "-C", device, "build/pdex.so"], check=True)
    mono = Path("third_party/monocypher")
    installer = work / "installer"
    run(["cc", "-std=c11", "-O2", "-DTARGET_EXTENSION=1", "-DTARGET_SIMULATOR=1",
         "-Idevice", "-I" + str(src), "-I" + str(mono), "-I" + str(mono / "optional"),
         "-I" + str(Path(os.environ["PLAYDATE_SDK_PATH"]) / "C_API"),
         "tests/download.c", "device/download.c", src / "ink.c", src / "package.c",
         src / "feed.c", mono / "monocypher.c", mono / "optional/monocypher-ed25519.c",
         "-lm", "-o", installer], check=True)
    storage = work / "storage"
    (storage / "Cartridges").mkdir(parents=True)

    def install(rev, fail=False):
        run([installer, "--failed-update" if fail else "--revision", storage, packages[rev]],
            cwd=work / str(rev), check=True)

    def play(stage):
        run([root / "build/module", "--revision", device / "build/pdex.so", stage],
            cwd=storage, check=True)

    def snapshot():
        return {p.relative_to(storage): p.read_bytes() for p in storage.rglob("*") if p.is_file()}

    install(1)
    play("first")
    before = snapshot()
    save, = (storage / "Saves").glob("*.sav")
    install(2, fail=True)
    assert snapshot() == before
    play("recovered")
    assert snapshot() == before
    install(2)
    assert save.read_bytes() == before[save.relative_to(storage)]
    installed = snapshot()
    pending = Path("Saves/pending.tmp")
    assert pending not in installed
    for fault, length in (("short-save", 159), ("failed-rename", 160)):
        play(fault)
        failed = snapshot()
        assert len(failed.pop(pending)) == length
        assert failed == installed, "Failed activation changed committed data"
        print(f"{fault}: original save and both installed revisions unchanged")
    play("updated")
    assert not (storage / pending).exists()
    assert list((storage / "Saves").glob("*.sav")) == [save]
    assert int.from_bytes(save.read_bytes()[84:88], "little") == 2
    after = snapshot()
    play("updated")
    assert snapshot() == after
    print("Ricochet 1 -> failed update -> 2: one save, BEST 100 after restart")
