"""Build the bearing fixture under a fresh ID without registering it."""
import json
from pathlib import Path
import shutil
import subprocess
import uuid
import zlib

game = "probe" + uuid.uuid4().hex[:10]
project = Path("games") / game
output = Path("build/local") / game
if output.exists():
    raise FileExistsError(output)
shutil.copytree("games/beacon", project)
try:
    manifest = project / "game.json"
    meta = json.loads(manifest.read_text())
    meta["id"] = game
    manifest.write_text(json.dumps(meta))
    subprocess.run(["make", "local-game", f"GAME={game}"], check=True)
    cart = (output / f"{game}-1.crank").read_bytes()
    pdx = output / "Beacon.pdx"
    # SDK 3.1.2 stores a compressed ARM image after its 48-byte header.
    if not cart or cart not in zlib.decompress((pdx / "pdex.bin").read_bytes()[48:]):
        raise ValueError("Cartridge missing in packaged ARM image")
    if f"bundleID=invalid.example.local.{game}.test" not in (pdx / "pdxinfo").read_text().splitlines():
        raise ValueError("Wrong test identity")
    subprocess.run(["./build/module", "--bearing", pdx / "pdex.so"], check=True)
finally:
    shutil.rmtree(project)
    if output.is_dir():
        shutil.rmtree(output)
