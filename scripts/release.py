"""CrankHub version policy, release gate and verified GitHub upload."""
import argparse
import catalog
import hashlib
import re
import subprocess
import tempfile
from pathlib import Path
from zipfile import ZipFile

INFO = Path("device/Source/pdxinfo")
IDENTITY = {"name": "CrankHub", "author": "Bill B.", "bundleID": "com.bruu.crankhub",
            "imagePath": "launcher"}
ART = ("launcher/icon.pdi", "launcher/card.pdi", "launcher/launchImage.pdi")
FILES = ("pdex.bin", "pdxinfo", "LUA-LICENSE.txt", *ART)


def parse(text):
    values = {}
    for line in text.splitlines():
        if not line.strip():
            continue
        key, sep, value = line.partition("=")
        if not sep or key in values or not value:
            raise ValueError(f"Bad pdxinfo line: {line}")
        values[key] = value
    return values


def numbers(meta):
    if not re.fullmatch(r"(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}", meta["version"]):
        raise ValueError("Expected MAJOR.MINOR.PATCH with no leading zeros")
    if not re.fullmatch(r"[1-9][0-9]*", meta["buildNumber"]):
        raise ValueError("Expected positive decimal buildNumber")
    return tuple(map(int, meta["version"].split("."))), int(meta["buildNumber"])


def validate(meta, previous=None):
    if any(meta.get(k) != v for k, v in IDENTITY.items()):
        raise ValueError("Unexpected product name, author or bundle ID")
    version, build = numbers(meta)
    if previous is not None:
        old, last = numbers(previous)
        if version <= old or build != last + 1:
            raise ValueError("Increase the semantic version and increment buildNumber by exactly one")


def bump(meta, part):
    validate(meta)
    version, build = numbers(meta)
    i = ["major", "minor", "patch"].index(part)
    next_version = (*version[:i], version[i] + 1, *([0] * (2 - i)))
    return {**meta, "version": ".".join(map(str, next_version)), "buildNumber": str(build + 1)}


def asset(meta):
    return Path("build") / f"{meta['name']}-{meta['version']}.zip"


def verify(path, meta):
    validate(meta)
    root = meta["name"] + ".pdx/"
    with ZipFile(path) as archive:
        if sorted(archive.namelist()) != sorted(root + n for n in FILES):
            raise ValueError("Expected exactly one top-level game.pdx folder and its device files")
        if archive.testzip() or any(not item.file_size for item in archive.infolist()):
            raise ValueError("Empty file or invalid CRC")
        for name in ART:
            if not archive.read(root + name).startswith(b"Playdate IMG"):
                raise ValueError(f"Bad launcher art: {name}")
        packaged = parse(archive.read(root + "pdxinfo").decode())
        if any(packaged.get(k) != v for k, v in meta.items()):
            raise ValueError("Stale or inconsistent packaged pdxinfo")
        if not archive.read(root + "pdex.bin").startswith(b"Playdate PDX"):
            raise ValueError("Invalid Playdate binary")


def checked_metadata():
    meta = parse(INFO.read_text())
    # Find the previous revision of pdxinfo, even after documentation commits.
    commits = subprocess.check_output(
        ["git", "log", "--first-parent", "-2", "--format=%H", "--", str(INFO)], text=True
    ).splitlines()
    if len(commits) != 2:
        raise ValueError("Full repository history required")
    old = subprocess.check_output(["git", "show", f"{commits[1]}:{INFO}"], text=True)
    validate(meta, parse(old))
    return meta


def game_files():
    extras = []
    for name, expected in catalog.files():
        path = Path("build/catalog") / name
        if path.read_bytes() != expected:
            raise ValueError(f"Stale catalog file {name}")
        if name.endswith(".crank") and (Path("build") / name).read_bytes() != expected:
            raise ValueError(f"Cartridge differs from the tested payload {name}")
        extras.append(path)
    return extras


def publish(meta):
    path = asset(meta)
    verify(path, meta)
    commit = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    tag = "v" + meta["version"]
    title = f"{meta['name']} {meta['version']} (build {meta['buildNumber']})"
    assets = [path, *game_files()]
    sums = "\n".join(f"- {p.name} `{hashlib.sha256(p.read_bytes()).hexdigest()}`" for p in assets)
    notes = (f"Upload **{path.name}** directly to [Playdate Sideload](https://play.date/account/sideload/). "
             "For USB, extract the ZIP first and copy the .pdx folder to Games.\n\n"
             "In the library press **Up → GitHub → A**, allow network access and choose **Ricochet** with A. "
             "Press A at the cabinet, undock the crank and press A to serve. Turn the crank to move. "
             "B returns to the arcade. Quit and reopen offline to test the install.\n\n"
             f"Also available via [Docker on your LAN](https://github.com/billbong/CrankHub/blob/{tag}/docs/NETWORK.md). "
             "GitHub reads the signed [catalog branch](https://github.com/billbong/CrankHub/tree/catalog/feed) on demand. New games can arrive without a new hub release. Standalone .crank files are optional for USB. "
             "catalog.json is for development. Only upload the ZIP to Playdate.\n\n"
             f"Author {meta['author']} · Bundle ID `{meta['bundleID']}`\n\n"
             f"SHA-256\n\n{sums}")
    subprocess.run(["gh", "release", "create", tag, *map(str, assets), "--target", commit,
                    "--title", title, "--notes", notes], check=True)
    with tempfile.TemporaryDirectory() as directory:
        subprocess.run(["gh", "release", "download", tag, "--dir", directory], check=True)
        for tested in assets:
            downloaded = Path(directory) / tested.name
            if tested == path:
                verify(downloaded, meta)
            if downloaded.read_bytes() != tested.read_bytes():
                raise ValueError(f"Published {tested.name} differs from tested file")
            print(f"Verified {tested.name} {hashlib.sha256(tested.read_bytes()).hexdigest()}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["check", "publish", "patch", "minor", "major"])
    command = parser.parse_args().command
    if command in ("check", "publish"):
        current = checked_metadata()
        if command == "publish":
            publish(current)
    else:
        current = bump(parse(INFO.read_text()), command)
        INFO.write_text("".join(f"{key}={value}\n" for key, value in current.items()))
    print(current["version"], current["buildNumber"])
