"""Build the provisional v1 USB package from a trusted local project."""
import argparse
import json
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import zlib

HEADER = struct.Struct("<4sBBHI16s10s18s8x")
PROJECTS = ("skywire", "ricochet", "sungrid")


RUNTIME = 5
MARKER = b"-- CrankHub runtime "


# Keep only executable source for the direct-call checks. Lua long strings
# and block comments can use any number of equals signs in their delimiters.
LITERALS = re.compile(
    rb"""(?:--)?\[(=*)\[.*?\]\1\]|--[^\r\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'""",
    re.DOTALL,
)


def runtime(data):
    source = data[128:-4]
    if not source.startswith(MARKER):
        return 1
    value = source[len(MARKER):].partition(b"\n")[0]
    if not re.fullmatch(rb"[2-9]", value):
        raise ValueError("Bad runtime declaration")
    return int(value)


def build(project, *, allow_shared=True):
    project = Path(project)
    meta = json.loads((project / "game.json").read_text())
    game, rev = meta["id"], meta["revision"]
    title, hint = meta["title"], meta["hint"]
    if not re.fullmatch("[a-z][a-z0-9]{0,14}", game) or type(rev) is not int or not 1 <= rev <= 9999:
        raise ValueError("Invalid game ID or revision")
    if not re.fullmatch("[A-Z]{1,9}", title) or not re.fullmatch("[A-Z0-9 ]{1,17}", hint) or hint.strip() != hint:
        raise ValueError("Invalid title or hint")
    rows = (project / "cover.txt").read_text().splitlines()
    if len(rows) != 16 or not all(re.fullmatch(r"[.#]{32}", row) for row in rows):
        raise ValueError("Cover must be 32 x 16 monochrome pixels")
    stamp = b"".join(int(row.replace(".", "0").replace("#", "1"), 2).to_bytes(4, "big") for row in rows)
    # Optional shared source is selected by the build author, never by the device.
    src = (project / "main.lua").read_bytes()
    if "shared" in meta:
        if not allow_shared:
            raise ValueError("Local dual builds require self-contained main.lua")
        src += b"\n" + (project / meta["shared"]).read_bytes()
    if not 1 <= len(src) <= 16384 or b"\0" in src or src.startswith(b"\x1b"):
        raise ValueError("Expected 1..16384 bytes of Lua source")
    level = meta.get("runtime", 1)
    if type(level) is not int or not 1 <= level <= RUNTIME or src.startswith(MARKER):
        raise ValueError("Invalid runtime level")
    code = LITERALS.sub(b" ", src)
    if level < 2 and re.search(rb"\b(sprite|blit|hitboxes|hitcircles)\s*\(", code):
        raise ValueError("Sprites and contacts require runtime 2")
    if level < 3 and re.search(rb"\bsweepcircle\s*\(", code):
        raise ValueError("Swept contacts require runtime 3")
    if level < 4 and re.search(rb"\b(tilemap|tileat|viewport|saveformat|memory)\s*\(", code):
        raise ValueError("Maps and game memory require runtime 4")
    if level < 5 and re.search(rb"\bmigrate\s*\(", code):
        raise ValueError("Save migration requires runtime 5")
    if level > 1:
        src = MARKER + str(level).encode() + b"\n" + src
        if len(src) > 16384:
            raise ValueError("Runtime declaration exceeds source limit")
    header = HEADER.pack(b"CRK\1", 1, 0, len(src), rev, game.encode(), title.encode(), hint.encode())
    body = header + stamp + src
    return f"{game}-{rev}.crank", body + struct.pack("<I", zlib.crc32(body))


def products():
    for game in PROJECTS:
        # The LAN mirror and protocol replays use frozen revision-one bytes.
        from base64 import b64decode
        name = f"{game}-1.crank"
        data = b64decode((Path("feed") / (name + ".txt")).read_bytes().strip(), validate=True)
        yield Path("build") / name, data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("project", type=Path, nargs="?")
    source.add_argument("--catalog", action="store_true", help="build all catalog games")
    parser.add_argument("--out", type=Path, default=Path("build"))
    parser.add_argument("--check", action="store_true", help="run the host engine before replacing output")
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    if args.catalog:
        if args.check:
            parser.error("--check expects a single project")
        for path, data in products():
            target = args.out / path.name
            target.write_bytes(data)
            print(target)
        raise SystemExit
    name, data = build(args.project)
    if args.check:
        with tempfile.TemporaryDirectory(dir=args.out) as staging:
            candidate = Path(staging) / name
            candidate.write_bytes(data)
            result = subprocess.run(["./build/test-hub", "--check", candidate])
            if result.returncode:
                raise SystemExit("Startup check failed. Output left unchanged.")
            candidate.replace(args.out / name)
    else:
        (args.out / name).write_bytes(data)
    print(args.out / name)
