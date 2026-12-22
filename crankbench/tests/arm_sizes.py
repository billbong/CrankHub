"""Report device-only file bytes and GNU size totals for local ARM builds."""
import csv
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED

from game import SHOWCASES, build_game, sideload
from release import FILES, INFO, parse, verify


def measure(name, elf, archive, cartridge=None):
    output = subprocess.check_output(
        ["arm-none-eabi-size", "--format=berkeley", "--radix=10", elf], text=True)
    text, data, bss, total = map(int, output.splitlines()[1].split()[:4])
    if not text or total != text + data + bss:
        raise ValueError(f"Unexpected ARM size output for {name}")
    with ZipFile(archive) as package:
        sizes = {item.filename.split("/", 1)[1]: item.file_size for item in package.infolist()}
    pdx = sum(sizes.values())
    binary = sizes["pdex.bin"]
    return (name, archive.stat().st_size, pdx, binary, pdx - binary,
            cartridge.stat().st_size if cartridge else "", text, data, bss)


def main():
    # Use the hub's device file list and validation without replacing its release ZIP.
    meta = parse(INFO.read_text())
    pdx = Path("device") / (meta["name"] + ".pdx")
    with TemporaryDirectory() as tmp:
        archive = Path(tmp) / "hub.zip"
        with ZipFile(archive, "x", ZIP_DEFLATED) as package:
            for name in FILES:
                package.write(pdx / name, f"{pdx.name}/{name}")
        verify(archive, meta)
        rows = [measure(meta["name"], "device/build/pdex.elf", archive)]
    for game in SHOWCASES:
        with build_game(game) as (work, cartridge, pdx):
            rows.append(measure(game, work / "build/pdex.elf", sideload(pdx), cartridge))

    report = csv.writer(sys.stdout, lineterminator="\n")
    report.writerow(("target", "zip_bytes", "device_pdx_bytes", "pdex_bin_bytes",
                     "other_pdx_bytes", "cartridge_bytes", "text_bytes", "data_bytes", "bss_bytes"))
    report.writerows(rows)


if __name__ == "__main__":
    main()
