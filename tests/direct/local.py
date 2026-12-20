"""Build the bearing fixture under a fresh ID without registering it."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import uuid
import zlib

game = "probe" + uuid.uuid4().hex[:10]
project = Path("games") / game
output = Path("build/local") / game
if output.exists():
    raise FileExistsError(output)

command = ["make", "local-game", f"GAME={game}"]
source = project / "main.lua"
pdx = output / "Beacon.pdx"


def build_and_play(vertical=False):
    subprocess.run(command, check=True)
    cart = (output / f"{game}-1.crank").read_bytes()
    arm = (pdx / "pdex.bin").read_bytes()
    # SDK 3.1.2 stores a compressed ARM image after its 48-byte header.
    if source.read_bytes() not in cart or cart not in zlib.decompress(arm[48:]):
        raise ValueError("Current Lua or cartridge missing from packaged ARM image")
    if f"bundleID=invalid.example.local.{game}.test" not in (pdx / "pdxinfo").read_text().splitlines():
        raise ValueError("Wrong test identity")
    mode = ["--dpad", output / f"{game}-1.crank"] if vertical else ["--bearing"]
    subprocess.run(["./build/module", *mode, pdx / "pdex.so"], check=True)
    return cart, arm


def snapshot():
    return {p: p.read_bytes() for p in output.rglob("*") if p.is_file()}


fixture = Path("games/beacon")
if fixture.is_symlink() or any(p.is_symlink() for p in fixture.iterdir()):
    raise ValueError("Expected a local fixture")
shutil.copytree(fixture, project)
try:
    manifest = project / "game.json"
    meta = json.loads(manifest.read_text())
    meta["id"] = game
    manifest.write_text(json.dumps(meta))
    if sys.argv[1:] == ["--dpad"]:
        source.write_text("""local direction = 0
local function update(angle, pressed, dx, dy)
    direction = dy
    return 0, 0, 0
end
local function draw()
    digits(20, 20, direction + 1, 1, 2)
end
return update, draw
""")
        build_and_play(vertical=True)
    else:
        cart, arm = build_and_play()
        source.write_text(source.read_text().replace("target + 137", "target + 113"))
        changed_cart, changed_arm = build_and_play()
        if cart == changed_cart or arm == changed_arm:
            raise ValueError("Lua edit did not update both outputs")

        valid = snapshot()
        source.write_text("return 0\n")
        result = subprocess.run(command, capture_output=True, text=True)
        if not result.returncode or "Lua initialization failed" not in result.stderr:
            raise RuntimeError(f"Expected a rejected Lua startup: {result.stderr}")
        if snapshot() != valid:
            raise ValueError("Failed rebuild changed retained outputs")
        print("Lua edit reached both outputs and failed startup preserved all files")
finally:
    shutil.rmtree(project)
    if output.is_dir():
        shutil.rmtree(output)
