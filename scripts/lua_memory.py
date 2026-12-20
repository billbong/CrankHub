"""Build an isolated Lua counter diagnostic with the regular hub SDK rules."""
from pathlib import Path
from shutil import copy
import subprocess
from tempfile import TemporaryDirectory, mkdtemp

root = Path(__file__).resolve().parents[1]
device = root / "device"
metadata = """name=Lua Memory Test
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
    (work / "probe.mk").write_text("UDEFS += -DHUB_LUA_MEMORY\nSIMCOMPILER += -DHUB_LUA_MEMORY\n")
    subprocess.run(["make", "-C", work, "-f", "Makefile", "-f", "probe.mk",
                    "PRODUCT=LuaMemory.pdx", "all"], check=True)
    pdx = work / "LuaMemory.pdx"
    if not set(metadata.splitlines()).issubset((pdx / "pdxinfo").read_text().splitlines()):
        raise ValueError("Diagnostic identity mismatch")
    if not (pdx / "pdex.bin").read_bytes().startswith(b"Playdate PDX"):
        raise ValueError("Missing ARM package")
    for binary in (work / "build/pdex.elf", pdx / "pdex.so"):
        if b"cart-lua idle" not in binary.read_bytes():
            raise ValueError(f"Diagnostic missing from {binary.name}")
    (root / "build").mkdir(exist_ok=True)
    output = Path(mkdtemp(dir=root / "build", prefix="lua-memory-")) / pdx.name
    pdx.rename(output)
    print(output.relative_to(root))
