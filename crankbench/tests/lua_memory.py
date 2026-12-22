"""Build an isolated Lua counter diagnostic with the regular hub SDK rules."""
from pathlib import Path
from shutil import copy
import subprocess
import re
from tempfile import TemporaryDirectory, mkdtemp

root = Path(__file__).resolve().parents[2]
device = root / "device"
metadata = """name=CrankBench Memory
author=Bill B.
bundleID=invalid.example.crankhub.luamemory.test
version=0.0.1
buildNumber=1
imagePath=launcher
"""
# Keep the same relative paths to src, scripts, games and third_party as device/.
with TemporaryDirectory(dir=root, prefix="lua-memory-") as tmp:
    work = Path(tmp)
    for name in ("Makefile", "main.c", "download.c", "download.h", "save_pd.h", "save_pd.c"):
        copy(device / name, work)
    source = work / "Source"
    source.mkdir()
    copy(device / "Source/LUA-LICENSE.txt", source)
    (source / "pdxinfo").write_text(metadata)
    (work / "main.c").rename(work / "player.c")
    copy(Path(__file__).with_name("memory.c"),work / "main.c")
    subprocess.run(["make", "-C", work,
                    "PRODUCT=LuaMemory.pdx", "all"], check=True)
    pdx = work / "LuaMemory.pdx"
    if not set(metadata.splitlines()).issubset((pdx / "pdxinfo").read_text().splitlines()):
        raise ValueError("Diagnostic identity mismatch")
    if not (pdx / "pdex.bin").read_bytes().startswith(b"Playdate PDX"):
        raise ValueError("Missing ARM package")
    for binary in (work / "build/pdex.elf", pdx / "pdex.so"):
        if b"cart-lua closed" not in binary.read_bytes():
            raise ValueError(f"Diagnostic missing from {binary.name}")
    (root / "build").mkdir(exist_ok=True)
    output = Path(mkdtemp(dir=root / "build", prefix="lua-memory-")) / pdx.name
    pdx.rename(output)
    log = subprocess.check_output(["build/module", "--ricochet-hub", output / "pdex.so"], text=True)
    if "active avg_fps=50 low_fps=50 max_ms=20" not in log:
        raise ValueError(log)
    samples = [line for line in log.splitlines() if line.startswith("cart-lua ")]
    if len(samples) != 4 or samples[-1] != "cart-lua closed live_bytes=0":
        raise ValueError(log)
    for phase, line in zip(("entry", "active", "exit"), samples):
        match = re.fullmatch(fr"cart-lua {phase} ricochet live_bytes=(\d+) peak_bytes=(\d+)", line)
        if not match or not 0 < int(match[1]) <= int(match[2]):
            raise ValueError(line)
    print(log, output.relative_to(root))
