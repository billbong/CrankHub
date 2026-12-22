"""Install live Ricochet and Relay revisions in a disposable SDK mock."""
import json
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

import cartridge
import feed


root = Path.cwd()
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    device = root / "device"
    project = copytree("games/ricochet", work / "ricochet")
    def fixture(folder, name, data):
        index, files = feed.live([(Path(name), data)])
        files[feed.INDEX] = index
        folder.mkdir(parents=True)
        for filename, payload in files.items():
            (folder / filename).write_bytes(payload)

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
        fixture(work / str(rev) / "feed", name, data)

    project = copytree("games/relay", work / "relay")
    source = (project / "main.lua").read_text()
    for rev in (1, 2, 3):
        manifest = project / "game.json"
        meta = json.loads(manifest.read_text())
        meta["revision"] = rev
        manifest.write_text(json.dumps(meta))
        (project / "main.lua").write_text(("local milestone = nil\n" if rev == 1 else "") + source)
        name, data = cartridge.build(project, allow_shared=False)
        fixture(work / f"relay-{rev}" / "feed", name, data)

    installer = root / "build/download-test"
    storage = work / "storage"
    (storage / "Cartridges").mkdir(parents=True)

    def install(rev, action="--revision"):
        run([installer, action, storage, packages[rev]],
            cwd=work / str(rev), check=True)

    def play(stage):
        run([root / "build/module", "--revision", device / "CrankHub.pdx/pdex.so", stage],
            cwd=storage, check=True)

    def snapshot(directory=None):
        directory = directory or storage
        return {p.relative_to(directory): p.read_bytes() for p in directory.rglob("*") if p.is_file()}

    install(1)
    play("first")
    before = snapshot()
    save, = (storage / "Saves").glob("*.sav")
    # Start at the packaged Hub library. Only the mock HTTP transport
    # supplies the live test feed. Writes use real files.
    menu = copytree(storage, work / "menu")
    def catalog(case, rev):
        run([root / "build/module", "--catalog", device / "CrankHub.pdx/pdex.so",
             work / str(rev) / "feed", case], cwd=menu, check=True)

    for case in ("cancel", "exit", "back"):
        catalog(case, 2)
        assert snapshot(menu) == before
        run([root / "build/module", "--revision", device / "CrankHub.pdx/pdex.so", "recovered"],
            cwd=menu, check=True)
        assert snapshot(menu) == before
    catalog("retry", 2)
    retried = snapshot(menu)
    run([root / "build/module", "--revision", device / "CrankHub.pdx/pdex.so", "replaced"],
        cwd=menu, check=True)
    assert snapshot(menu) == retried
    print("Partial game: cancel, terminate, disconnect, timeout, explicit retry and offline BEST 100 passed")
    menu = copytree(storage, work / "uninterrupted")
    catalog("update", 2)
    assert snapshot(menu) == retried
    newer = snapshot(menu)
    assert not (menu / "Cartridges" / packages[1]).exists()
    assert int.from_bytes(newer[save.relative_to(storage)][84:88], "little") == 2
    catalog("installed", 2)
    catalog("older", 1)
    assert snapshot(menu) == newer
    run([installer, "--compare", menu, packages[10]], cwd=work / "10", check=True)
    assert snapshot(menu) == newer
    print("Hub Up -> live update -> Ricochet 2 BEST 100, installed and older rows passed")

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
    incoming = sizes[2] + (work / "2/feed" / feed.INDEX).stat().st_size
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
    old_part.write_bytes((work / "2/feed" / feed.INDEX).read_bytes() + b"x")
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
    # With room only for the package, an exact retained listing suffices.
    # Neither a corrupt receipt nor a valid list for a different build counts.
    target = storage / "Cartridges" / packages[2]
    receipt = storage / "Evidence" / packages[2]
    data, proof = target.read_bytes(), receipt.read_bytes()
    target.rename(work / "held-revision")
    other, _ = feed.live([(Path(packages[2]), data[:-1] + bytes([data[-1] ^ 1]))])
    assets.mkdir()
    with asset.open("wb") as f:
        f.truncate(exact + len(proof))
    for bad in (proof[:-1], other):
        receipt.write_bytes(bad)
        install(2, "--quota")
        assert receipt.read_bytes() == bad and not target.exists()
    receipt.write_bytes(proof)
    with asset.open("r+b") as f:
        f.truncate(exact + len(proof) + 1)
    install(2, "--quota")
    with asset.open("r+b") as f:
        f.truncate(exact + len(proof))
    install(2, "--reuse")
    assert target.read_bytes() == data and receipt.read_bytes() == proof
    assets.rename(work / "held-reinstall-assets")
    print("Reinstall at exactly 32 MiB, one-byte overflow and mismatched receipts passed")
    installed = snapshot()
    pending = Path("Saves/pending.tmp")
    assert pending not in installed
    # Both games are valid. Losing the old receipt must not rebind the score.
    original_proof = storage / "Evidence" / packages[1]
    prior = original_proof.read_bytes()
    for bad in (None, proof, prior[:-1]):
        if bad is None:
            original_proof.unlink()
        else:
            original_proof.write_bytes(bad)
        unchanged = snapshot()
        run([root / "build/module", "--recovery", device / "CrankHub.pdx/pdex.so",
             "missing-prior"], cwd=storage, check=True)
        assert snapshot() == unchanged
    original_proof.write_bytes(prior)
    assert snapshot() == installed
    print("Missing, mismatched and truncated earlier receipts left the original score unchanged")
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
        run([root / "build/module", "--recovery", device / "CrankHub.pdx/pdex.so", case],
            cwd=storage, check=True)

    # An installed game whose own receipt is unreadable must tell the
    # player saving is unavailable, leaving committed progress untouched.
    receipt.write_bytes(proof[:-1])
    unchanged = snapshot()
    launch("broken-receipt")
    assert snapshot() == unchanged
    receipt.write_bytes(proof)
    assert snapshot() == after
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
    for rev in (1, 2, 3):
        name = f"relay-{rev}.crank"
        folder = work / f"relay-{rev}" / "feed"
        run([installer, "--revision", storage, name], cwd=folder.parent, check=True)

        def relay(stage, directory=storage, *fault):
            run([root / "build/module", "--relay-save", device / "CrankHub.pdx/pdex.so",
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
            # Legacy USB copies share one cabinet. Remove the complete game.
            active, = (storage / "Saves").glob("*.sav")
            active.with_name(active.name + ".0001.bak").write_bytes(flipped(active.read_bytes(), 152))
            before = snapshot()
            for keep_proof in (True, False):
                library = copytree(storage, work / f"reinstall-{keep_proof}")
                run([root / "build/module", "--manage", device / "CrankHub.pdx/pdex.so", "relay"],
                    cwd=library, check=True)
                expected = {p: data for p, data in before.items() if p.parts[0] != "Cartridges"}
                assert snapshot(library) == expected and not list((library / "Cartridges").iterdir())
                if not keep_proof:
                    (library / "Evidence" / name).rename(work / "held-proof")
                run([installer, "--revision", library, name], cwd=folder.parent, check=True)
                expected[Path("Cartridges") / name] = before[Path("Cartridges") / name]
                assert snapshot(library) == expected
                assert relay("base", library, "single") == (2, 2)
                assert snapshot(library) == expected
            print("Removed all three Relay copies, reinstalled latest and retained BEST 100 and BASE")
            (storage / "Evidence").rename(storage / "held")
            unsigned = snapshot()
            assert relay("legacy") == (2, 2)
            assert snapshot() == unsigned
