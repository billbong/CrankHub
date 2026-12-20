"""Generate disposable publisher evidence for the host-only continuity check."""
import json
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
    run([Path("build/save-test").resolve()], cwd=root, check=True)
