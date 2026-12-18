"""Create an offline hardware ZIP, excluding simulator binaries and SDK files."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

pdx = Path("device/CrankBench.pdx")
metadata = dict(line.split("=", 1) for line in (pdx / "pdxinfo").read_text().splitlines() if "=" in line)
out = Path("build") / f"CrankBench-{metadata['version']}.zip"
files = ("pdex.bin", "pdxinfo", "LUA-LICENSE.txt")
with ZipFile(out, "w", compression=ZIP_DEFLATED) as archive:
    for name in files:
        archive.write(pdx / name, f"{pdx.name}/{name}")
with ZipFile(out) as archive:
    if archive.testzip() is not None or any(item.file_size == 0 for item in archive.infolist()):
        raise SystemExit("Invalid device ZIP")
print(out)
