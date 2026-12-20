"""Generate disposable publisher evidence for the host-only continuity check."""
import json
import sys
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory
from unittest.mock import patch

import cartridge
import feed


def package(project):
    name, data = cartridge.build(project, allow_shared=False)
    return Path(name), data


def signed_index(folder, publisher, packages):
    with patch.object(feed, "products", return_value=packages):
        files, _ = feed.assemble(publisher)
    folder.mkdir()
    (folder / "index.txt").write_bytes(files["index.txt"])
    for name, data in packages:
        (folder / name).write_bytes(data)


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
        publisher = root / "fixture.pem"
        feed.openssl("genpkey", "-algorithm", "Ed25519", "-out", publisher)
        # Model explicit approval independently of the catalog being checked.
        public = feed.openssl("pkey", "-in", publisher, "-pubout", "-outform", "DER")
        (root / "approved").write_text(public[-32:].hex())
        signed_index(root / "original", publisher, [first, other])
        signed_index(root / "update", publisher, [second])
        meta["hint"] = "LOCK WITH A"
        manifest.write_text(json.dumps(meta))
        signed_index(root / "conflict", publisher, [package(project)])
        different = root / "other.pem"
        feed.openssl("genpkey", "-algorithm", "Ed25519", "-out", different)
        second_public = feed.openssl("pkey", "-in", different, "-pubout", "-outform", "DER")
        (root / "approved-other").write_text(second_public[-32:].hex())
        signed_index(root / "different", different, [second])

        device = root / "device"
        (device / "Cartridges").mkdir(parents=True)
        (device / "Evidence").mkdir()
        # Independent approval stands in for trusted hub-owned storage.
        (device / "approved").write_bytes((root / "approved").read_bytes())
        run([binary], cwd=root, check=True)
        device.rename(storage / "device")
        other_signer = (root / "different/index.txt").read_bytes()
        other_build = (root / "conflict/index.txt").read_bytes()
        return other_signer, other_build


with TemporaryDirectory() as tmp:
    pd = sys.argv[1:] == ["--playdate"]
    binary = Path("build/save-pd-test" if pd else "build/save-test").resolve()
    other_signer, other_build = install(Path(tmp), binary)
    # Source packages and signing fixtures are gone before every offline run.
    device = Path(tmp) / "device"
    proof = device / "Evidence/beacon-2.crank"
    original = proof.read_bytes()
    run([binary, "--offline"], cwd=device, check=True)
    proof.unlink()
    run([binary, "--denied"], cwd=device, check=True)
    for mismatch in (other_signer, other_build):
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
