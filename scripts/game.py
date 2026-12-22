"""Local dual builds for fixed fixtures and trusted Lua projects."""
import argparse
from contextlib import ExitStack, contextmanager
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

import cartridge
from release import arm_image

ROOT = Path(__file__).resolve().parents[1]
ZIP_PAIR = ("skywire", "ricochet")
SHOWCASES = ZIP_PAIR
GAMES = (*SHOWCASES, "starter")


def build_game(game, *, metadata=None, local=False):
    if local:
        if not re.fullmatch("[a-z][a-z0-9]{0,14}", game):
            raise ValueError("Expected a local game ID")
    elif game not in GAMES:
        raise ValueError("Unsupported standalone game")
    return _build_project(ROOT / "games" / game, metadata=metadata, local=local)


@contextmanager
def _build_project(project, *, metadata=None, local=False):
    game = project.name
    if local:
        if any(path.is_symlink() for path in (project.parent, project, ROOT / "build",
                                              ROOT / "build/local", ROOT / "build/local" / game)):
            raise ValueError("Local build directories must not be symbolic links")
        for filename in ("game.json", "main.lua", "cover.txt"):
            path = project / filename
            if path.is_symlink() or not path.is_file():
                raise ValueError(f"Expected a regular project file: {filename}")
    name, payload = cartridge.build(project, allow_shared=not local)
    _, _, _, _, revision, ident, title, hint = cartridge.HEADER.unpack_from(payload)
    if ident.rstrip(b"\0").decode() != game:
        raise ValueError("Project ID does not match directory")
    title = title.rstrip(b"\0").decode().title()
    namespace = "local" if local else "crankhub"
    metadata = metadata or [
        f"name={title} Test", "author=Bill B.", f"bundleID=invalid.example.{namespace}.{game}.test",
        f"version=0.0.{revision}", f"buildNumber={revision}",
    ]
    with tempfile.TemporaryDirectory(prefix=f"{game}-", dir=ROOT / "build") as tmp:
        work = Path(tmp)
        source = work / "Source"
        source.mkdir()
        shutil.copy(ROOT / "device/Source/LUA-LICENSE.txt", source)
        (source / "pdxinfo").write_text("\n".join(metadata) + "\n")
        for file in ("main.c", "Makefile"):
            shutil.copy(ROOT / "standalone" / file, work)
        if local:
            # The packer admits only uppercase letters, digits and spaces in hints.
            help_text = hint.rstrip(b"\0").decode()
            (work / "controls.h").write_text(
                '#define LOCAL_LUA_DPAD 1\n'
                '#define FOOTER_X 348\n#define FOOTER_WIDTH 52\n'
                '#define CRANK_HELP "CONTROLS"\n'
                f'#define ACTION_HELP "{help_text}"\n')
        else:
            shutil.copy(project / "controls.h", work)
        (work / "package_name.h").write_text(f'#define PACKAGE_NAME "{name}"\n')
        (work / "build").mkdir()
        (work / "build/payload.inc").write_text(",".join(map(str, payload)) + "\n")
        subprocess.run(["make", "-C", work, "-j2", "all"], check=True)
        pdx = work / "Standalone.pdx"
        for file in (work / "build/pdex.elf", pdx / "pdex.so"):
            if payload not in file.read_bytes():
                raise ValueError(f"{game} payload missing from {file.name}")
        if payload not in arm_image((pdx / "pdex.bin").read_bytes()):
            raise ValueError("Cartridge missing from final ARM image")
        if not set(metadata).issubset((pdx / "pdxinfo").read_text().splitlines()):
            raise ValueError("Packaged metadata mismatch")
        pair = work / "outputs"
        pair.mkdir()
        (pair / name).write_bytes(payload)
        if local:
            subprocess.run([ROOT / "build/test-hub", "--check", pair / name], check=True)
        result = pair / f"{title}.pdx"
        pdx.rename(result)
        yield work, pair / name, result


def sideload(pdx, *, version=None):
    """Package only handheld files under one PDX root."""
    stem = pdx.stem if version else f"{pdx.stem}-Test"
    suffix = f"-{version}" if version else ""
    path = pdx.parent / f"{stem}{suffix}.zip"
    files = {f"{stem}.pdx/{name}": pdx / name
             for name in ("pdxinfo", "pdex.bin", "LUA-LICENSE.txt")}
    with ZipFile(path, "x", ZIP_DEFLATED) as archive:
        for name, source in files.items():
            if version:
                # ZipInfo defaults to a fixed timestamp for reproducible candidates.
                archive.writestr(ZipInfo(name), source.read_bytes(), ZIP_DEFLATED)
            else:
                archive.write(source, name)
    with ZipFile(path) as archive:
        if archive.namelist() != list(files) or archive.testzip():
            raise ValueError("Invalid sideload ZIP")
        for name, source in files.items():
            data = archive.read(name)
            if not data or data != source.read_bytes():
                raise ValueError(f"Incorrect packaged file: {name}")
    return path


def install(games, *, local=False):
    with ExitStack() as builds:
        staged = []
        for game in games:
            work, package, pdx = builds.enter_context(build_game(game, local=local))
            archive = sideload(pdx)
            output = ROOT / ("build/local" if local else "build/games") / game
            output.parent.mkdir(exist_ok=True)
            previous = work / "previous"
            if output.exists():
                # Never discard unrelated files in an existing output directory.
                old_pdx = output / pdx.name
                carts = list(output.glob(f"{game}-*.crank"))
                allowed = {old_pdx, *carts}
                old_zip = output / archive.name
                if old_zip.is_file() and not old_zip.is_symlink():
                    allowed.add(old_zip)
                if (output.is_symlink() or old_pdx.is_symlink() or not old_pdx.is_dir()
                        or len(carts) != 1 or not carts[0].is_file()
                        or set(output.iterdir()) != allowed
                        or any(not f.is_file() or not (pdx / f.name).is_file()
                               for f in old_pdx.iterdir())):
                    raise ValueError(f"Unexpected output directory: {output}")
            staged.append((package.parent, output, previous))

        # Publish only complete batches. Undo earlier moves if a later rename fails.
        with ExitStack() as rollback:
            for ready, output, previous in staged:
                if output.exists():
                    output.rename(previous)
                    rollback.callback(previous.rename, output)
                ready.rename(output)
                rollback.callback(output.rename, ready)
            rollback.pop_all()
        for _, output, _ in staged:
            for file in sorted(output.iterdir()):
                print(file.relative_to(ROOT))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--local", action="store_true", help="trusted self-contained Lua project")
    parser.add_argument("game")
    args = parser.parse_args()
    if args.local:
        install((args.game,), local=True)
    else:
        install(ZIP_PAIR if args.game == "both" else (args.game,))
