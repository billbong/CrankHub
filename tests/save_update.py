"""Install locally signed Ricochet and Relay revisions in a disposable SDK mock."""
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
    sizes = {}
    for rev in (1, 2, 10):
        manifest = project / "game.json"
        meta = json.loads(manifest.read_text())
        meta["revision"] = rev
        manifest.write_text(json.dumps(meta))
        name, data = cartridge.build(project, allow_shared=False)
        packages[rev] = name
        sizes[rev] = len(data)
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

    def install(rev, action="--revision"):
        run([installer, action, storage, packages[rev]],
            cwd=work / str(rev), check=True)

    def play(stage):
        run([root / "build/module", "--revision", device / "build/pdex.so", stage],
            cwd=storage, check=True)

    def snapshot(directory=None):
        directory = directory or storage
        return {p.relative_to(directory): p.read_bytes() for p in directory.rglob("*") if p.is_file()}

    install(1)
    play("first")
    before = snapshot()
    save, = (storage / "Saves").glob("*.sav")
    # Start at the packaged Hub library. Only the mock HTTP transport
    # supplies the local publisher's signed feed. Writes use real files.
    menu = copytree(storage, work / "menu")
    def catalog(case, rev):
        run([root / "build/module", "--catalog", device / "build/pdex.so",
             work / str(rev) / "feed", case], cwd=menu, check=True)

    for case in ("cancel", "exit", "back"):
        catalog(case, 2)
        assert snapshot(menu) == before
        run([root / "build/module", "--revision", device / "build/pdex.so", "recovered"],
            cwd=menu, check=True)
        assert snapshot(menu) == before
    catalog("retry", 2)
    retried = snapshot(menu)
    run([root / "build/module", "--revision", device / "build/pdex.so", "updated"],
        cwd=menu, check=True)
    assert snapshot(menu) == retried
    print("Partial game: cancel, terminate, disconnect, timeout, explicit retry and offline BEST 100 passed")
    menu = copytree(storage, work / "uninterrupted")
    catalog("update", 2)
    assert snapshot(menu) == retried
    both = snapshot(menu)
    assert both[Path("Cartridges") / packages[1]] == before[Path("Cartridges") / packages[1]]
    assert int.from_bytes(both[save.relative_to(storage)][84:88], "little") == 2
    catalog("installed", 2)
    catalog("installed", 1)  # Exact filename wins even with a later version.
    assert snapshot(menu) == both
    (menu / "Cartridges" / packages[1]).rename(work / "held-first")
    newer = snapshot(menu)
    catalog("older", 1)
    assert snapshot(menu) == newer
    run([installer, "--compare", menu, packages[10]], cwd=work / "10", check=True)
    assert snapshot(menu) == newer
    print("Hub Up -> signed update -> Ricochet 2 BEST 100, installed and older rows passed")

    for action in ("--slots", "--short-game", "--failed-update"):
        install(2, action)
        assert snapshot() == before
        play("recovered")
        assert snapshot() == before

    # Only installed content and the two concurrent staging files count.
    # Use a sparse nested asset in a disposable library to reach the limit.
    assets = storage / "Cartridges/assets"
    assets.mkdir()
    asset = assets / ".fixture"
    incoming = sizes[2] + (work / "2/feed/index.txt").stat().st_size
    exact = 32 * 1024 * 1024 - incoming - (storage / "Cartridges" / packages[1]).stat().st_size
    with asset.open("wb") as f:
        f.truncate(exact + 1)
    backup = storage / "Saves/recovery.bak"
    backup.write_bytes(save.read_bytes())
    before_limit = snapshot()
    install(2, "--quota")
    play("recovered")
    assert snapshot() == before_limit
    del before_limit
    with asset.open("r+b") as f:
        f.truncate(exact)
    # A stale temporary proof coexists with the new package until rewritten.
    old_part = storage / "Evidence/.index.part"
    old_part.write_bytes((work / "2/feed/index.txt").read_bytes() + b"x")
    install(2, "--quota")
    old_part.rename(work / "held-part")
    partial = storage / "Cartridges/.crankhub.part"
    with partial.open("wb") as f:
        f.truncate(incoming + 1)
    install(2, "--quota")
    assert partial.stat().st_size == incoming + 1
    partial.rename(work / "held-package")
    install(2, "--bad-stat")
    install(2, "--grow")
    install(2, "--retry-grow")
    play("recovered")
    install(2)
    assert backup.read_bytes() == before[save.relative_to(storage)]
    assert asset.stat().st_size == exact
    assets.rename(work / "held-assets")
    print("Ricochet: slots, staging errors, 32 MiB boundary and offline recovery passed")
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

    # Work on the actual save made above. Each invocation starts a fresh
    # offline Hub process and enters the game through the library.
    def launch(case):
        run([root / "build/module", "--recovery", device / "build/pdex.so", case],
            cwd=storage, check=True)

    valid = save.read_bytes()

    def flipped(data, at):
        return data[:at] + bytes([data[at] ^ 1]) + data[at+1:]

    for case, record in (("read-error", valid), ("unstable", valid),
                         ("unknown", valid[:3] + b"\x03" + valid[4:]),
                         ("magic", flipped(valid, 0)), ("short", valid[:-1]),
                         ("publisher", flipped(valid, 4)), ("game", flipped(valid, 68)),
                         ("revision", flipped(valid, 84)), ("digest", flipped(valid, 88))):
        save.write_bytes(record)
        unchanged = snapshot()
        launch(case)
        assert snapshot() == unchanged, case

    damaged = flipped(valid, 152)
    save.write_bytes(damaged)
    unchanged = snapshot()
    for case in ("disk-full", "short-backup", "backup-fail"):
        launch(case)
        failed = snapshot()
        failed.pop(pending)
        assert failed == unchanged, case
    first = save.with_name(save.name + ".0001.bak")
    for case in ("backup-read", "reset-fail", "late-read"):
        launch(case)
        assert save.read_bytes() == first.read_bytes() == damaged
        assert not save.with_name(save.name + ".0002.bak").exists()
    launch("reset")
    empty = save.read_bytes()
    assert len(empty) == 160 and empty[:152] == valid[:152] and empty[152:156] == bytes(4)
    assert first.read_bytes() == damaged and not (storage / pending).exists()
    launch("empty")
    assert save.read_bytes() == empty
    launch("exit-retry")
    assert save.read_bytes() == valid
    play("updated")
    second = flipped(valid, 159)
    save.write_bytes(second)
    launch("reset")
    assert save.read_bytes() == empty and first.read_bytes() == damaged
    assert save.with_name(save.name + ".0002.bak").read_bytes() == second
    assert list(save.parent.glob("*.sav")) == [save]
    print("Ricochet: two exact backups, empty restart, exit retry and protected errors passed")

    # Repeat with a separate library. Relay 1 models a score-only Lua game.
    storage = work / "relay-storage"
    (storage / "Cartridges").mkdir(parents=True)
    project = copytree("games/relay", work / "relay")
    source = (project / "main.lua").read_text()
    for rev in (1, 2, 3):
        manifest = project / "game.json"
        meta = json.loads(manifest.read_text())
        meta["revision"] = rev
        manifest.write_text(json.dumps(meta))
        (project / "main.lua").write_text(("local milestone = nil\n" if rev == 1 else "") + source)
        name, data = cartridge.build(project, allow_shared=False)
        with patch.object(feed, "products", return_value=[(Path(name), data)]):
            files, _ = feed.assemble(key)
        folder = work / f"relay-{rev}" / "feed"
        folder.mkdir(parents=True)
        for filename, payload in files.items():
            (folder / filename).write_bytes(payload)
        run([installer, "--revision", storage, name], cwd=folder.parent, check=True)

        def relay(stage, directory=storage, *fault):
            run([root / "build/module", "--relay-save", device / "build/pdex.so",
                 str(rev), stage, *fault], cwd=directory, check=True)
            record, = (directory / "Saves").glob("*.sav")
            saved = record.read_bytes()
            assert len(saved) == 160
            assert int.from_bytes(saved[84:88], "little") == rev
            packed = int.from_bytes(saved[152:156], "little")
            assert packed & 0xfffff == (200 if stage in ("win", "retry", "wake", "restored") else 100)
            return saved[3], packed >> 20

        if rev == 1:
            assert relay("first") == (1, 0)
        elif rev == 2:
            # Activate the new revision, then lose the milestone write on exit.
            assert relay("short") == (1, 0)
            assert relay("earn") == (2, 1)
            # Each branch starts with SHIP and BEST 100. Finish SHIP and BASE
            # offline, then retry either on B or in a new process after exit.
            original = snapshot()
            assert pending not in original
            for fault, size in (("open", None), ("write", 0), ("flush", 160), ("rename", 160)):
                for stage in ("full", "retry", "wake"):
                    library = copytree(storage, work / f"{fault}-{stage}")
                    if stage == "full":
                        assert relay(stage, library, fault) == (2, 1)
                        failed = snapshot(library)
                        if size is not None:
                            assert len(failed.pop(pending)) == size
                        assert failed == original
                        assert relay("win", library) == (2, 2)
                    else:
                        assert relay(stage, library, fault) == (2, 2)
                    recovered = snapshot(library)
                    assert recovered.keys() == original.keys()
                    changed = [p for p in original if recovered[p] != original[p]]
                    assert len(changed) == 1 and changed[0].suffix == ".sav"
                    assert relay("restored", library) == (2, 2)
                    assert snapshot(library) == recovered
                print(f"Relay ENOSPC at {fault}: resume, exit retry and offline replay retained BEST 200, BASE")
            assert relay("resume") == (2, 2)
        else:
            assert relay("base") == (2, 2)
            # Keep the lower revisions, active record and recovery copy intact.
            active, = (storage / "Saves").glob("*.sav")
            active.with_name(active.name + ".0001.bak").write_bytes(flipped(active.read_bytes(), 152))
            before = snapshot()
            # Fill the other three slots with USB revisions, then remove
            # revision 3 in the middle and check the new selection (4).
            full = copytree(storage, work / "full-library")
            for extra in (4, 5, 6):
                manifest.write_text(json.dumps({**meta, "revision": extra}))
                usb_name, usb_data = cartridge.build(project, allow_shared=False)
                (full / "Cartridges" / usb_name).write_bytes(usb_data)
            all_six = snapshot(full)
            run([root / "build/module", "--manage", device / "build/pdex.so", "middle"],
                cwd=full, check=True)
            expected = all_six.copy()
            expected[Path("held-package")] = expected.pop(Path("Cartridges") / name)
            assert snapshot(full) == expected
            (full / "held-package").rename(work / "held-middle")
            run([installer, "--revision", full, name], cwd=folder.parent, check=True)
            assert snapshot(full) == all_six
            print("Full library: removed Relay 3, selected 4 and restored all six revisions")

            for keep_proof in (True, False):
                run([root / "build/module", "--manage", device / "build/pdex.so", "relay"],
                    cwd=storage, check=True)
                held = storage / "held-package"
                assert held.read_bytes() == before[Path("Cartridges") / name]
                held.rename(work / f"held-cart-{keep_proof}")
                expected = before.copy()
                expected.pop(Path("Cartridges") / name)
                assert snapshot() == expected
                if not keep_proof:
                    (storage / "Evidence" / name).rename(work / "held-proof")
                run([installer, "--revision", storage, name], cwd=folder.parent, check=True)
                assert snapshot() == before
                assert relay("base") == (2, 2)
                assert snapshot() == before
            print("Relay reinstall: BEST 100 and BASE retained in one unchanged save")
            (storage / "Evidence").rename(storage / "held")
            unsigned = snapshot()
            assert relay("legacy") == (2, 2)
            assert snapshot() == unsigned
