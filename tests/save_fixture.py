"""Generate disposable publisher evidence for the host-only continuity check."""
import json
import sys
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

import cartridge
import feed


def package(project):
    name, data = cartridge.build(project, allow_shared=False)
    return Path(name), data


def snapshot(folder, namespace, packages):
    index, _ = feed.render(packages, namespace)
    folder.mkdir()
    (folder / "index.txt").write_bytes(index)
    for name, data in packages:
        (folder / name).write_bytes(data)
    return feed.pin(index)


def install(storage, binary):
    with TemporaryDirectory() as tmp:
        root = Path(tmp)
        project = copytree("games/beacon", root / "project")
        first = package(project)
        other = package("games/relay")
        manifest = project / "game.json"
        meta = json.loads(manifest.read_text())
        meta["revision"] = 2
        manifest.write_text(json.dumps(meta))
        second = package(project)
        publisher = b"a" * 64
        (root / "approved").write_bytes(publisher)
        pins = snapshot(root / "original", publisher, [first, other])
        pins += snapshot(root / "update", publisher, [second])
        meta["hint"] = "LOCK WITH A"
        manifest.write_text(json.dumps(meta))
        pins += snapshot(root / "conflict", publisher, [package(project)])
        different = b"b" * 64
        (root / "approved-other").write_bytes(different)
        pins += snapshot(root / "different", different, [second])
        (root / "test_catalogs.inc").write_text(pins)
        run(["make", "save-pd-fixture" if pd else "save-fixture", f"FIXTURES={root}"], check=True)

        device = root / "device"
        (device / "Cartridges").mkdir(parents=True)
        (device / "Evidence").mkdir()
        # Independent approval stands in for trusted hub-owned storage.
        (device / "approved").write_bytes((root / "approved").read_bytes())
        run([binary], cwd=root, check=True)
        device.rename(storage / "device")
        other_namespace = (root / "different/index.txt").read_bytes()
        other_build = (root / "conflict/index.txt").read_bytes()
        return other_namespace, other_build


with TemporaryDirectory() as tmp:
    pd = sys.argv[1:] == ["--playdate"]
    binary = Path("build/save-pd-test" if pd else "build/save-test").resolve()
    other_namespace, other_build = install(Path(tmp), binary)
    # Source packages and fixture manifests are gone before every offline run.
    device = Path(tmp) / "device"
    proof = device / "Evidence/beacon-2.crank"
    original = proof.read_bytes()
    run([binary, "--offline"], cwd=device, check=True)
    proof.unlink()
    run([binary, "--denied"], cwd=device, check=True)
    for mismatch in (other_namespace, other_build):
        proof.write_bytes(mismatch)
        run([binary, "--denied"], cwd=device, check=True)
    proof.write_bytes(original)
    run([binary, "--offline"], cwd=device, check=True)
    print("Fresh processes: Beacon revisions linked, Relay separate, missing/wrong proof denied, restored proof accepted")

    saves = device / "Saves"
    if not pd:
        saves.mkdir()

    def records():
        return {p.name: p.read_bytes() for p in saves.glob("*.sav")}

    run([binary, "--seed"], cwd=device, check=True)
    before = records()
    assert len(before) == 2 and all(len(data) == 160 for data in before.values())
    if pd:
        proof.unlink()
        run([binary, "--no-proof"], cwd=device, check=True)
        proof.write_bytes(original)
        run([binary, "--io-errors"], cwd=device, check=True)
        assert records() == before
        print("SDK mock: missing proof, stat, flush and rename failures preserved active files")
    beacon = next(saves.glob("*-beacon.sav"))
    damaged = bytearray(before[beacon.name])
    damaged[152] ^= 1
    beacon.write_bytes(damaged)
    run([binary, "--bad-record"], cwd=device, check=True)
    assert beacon.read_bytes() == damaged
    beacon.write_bytes(before[beacon.name])

    run([binary, "--short"], cwd=device, check=True)
    assert records() == before and (saves / "pending.tmp").stat().st_size == 159
    stopped = run([binary, "--interrupt"], cwd=device)
    assert stopped.returncode == 42 and records() == before
    assert (saves / "pending.tmp").stat().st_size == 160
    run([binary, "--advance"], cwd=device, check=True)
    run([binary, "--reloaded"], cwd=device, check=True)
    after = records()
    assert after.keys() == before.keys() and not (saves / "pending.tmp").exists()
    assert [name for name in after if after[name] != before[name]] == [beacon.name]
    print("Disk: short write and interrupted rename preserved both saves, Beacon 2 reopened at 37, Relay at 200")
    run([binary, "--bounds"], cwd=device, check=True)

    # Interrupt both publish points with an unlock-bearing schema 2 record.
    damaged = bytearray(beacon.read_bytes())
    assert damaged[3] == 2
    damaged[155] ^= 1
    beacon.write_bytes(damaged)
    backup = beacon.with_name(beacon.name + ".0001.bak")
    for step in ("--stop-backup", "--stop-reset"):
        assert run([binary, step], cwd=device).returncode == 42
        assert beacon.read_bytes() == damaged
        assert backup.exists() == (step == "--stop-reset")
    assert backup.read_bytes() == damaged
    run([binary, "--recover"], cwd=device, check=True)
    assert list(saves.glob("*.bak")) == [backup] and backup.read_bytes() == damaged
    assert not (saves / "pending.tmp").exists()
    assert all(records()[k] == v for k, v in after.items() if k != beacon.name)
    print("Interrupted backup and reset: original retained, one backup, empty active score and unlock")
