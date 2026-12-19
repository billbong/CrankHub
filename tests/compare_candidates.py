"""Compare the privately delivered Test ZIPs with the first standalone candidates."""
import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from zipfile import ZipFile
import zlib

DELIVERED = {
    "skywire": "01209a9da97487a863e035c9169743dfbef9a027f7f859379a03841abb42403c",
    "ricochet": "e06ba5beec0273efaccf4d315e70c019c71cce0059ac91c0199eba485e5294e0",
}


def read_pdx(path, stem, expected_hash=None):
    data = path.read_bytes()
    digest = sha256(data).hexdigest()
    if expected_hash and digest != expected_hash:
        raise ValueError(f"{path} is not the delivered ZIP")
    print(path.name, digest)
    names = ("pdex.bin", "LUA-LICENSE.txt", "pdxinfo")
    prefix = stem + ".pdx/"
    with ZipFile(BytesIO(data)) as archive:
        if sorted(archive.namelist()) != sorted(prefix + n for n in names):
            raise ValueError(f"Unexpected layout in {path}")
        return tuple(archive.read(prefix + n) for n in names)


def compare(game, original, candidates):
    title = game.title()
    folder = candidates / game / "0.1.0-1"
    arm, license_text, info = read_pdx(original, title + "-Test", DELIVERED[game])
    binary, license_new, manifest = read_pdx(folder / f"{title}-0.1.0-1.zip", title)
    if arm != binary or license_text != license_new:
        raise ValueError(f"{game} ARM or license differs")
    # SDK 3.1.2 places the compressed image after a 48-byte PDX header.
    cart = (folder / f"{game}-1.crank").read_bytes()
    if not cart or cart not in zlib.decompress(arm[48:]):
        raise ValueError(f"{game} cartridge absent from ARM image")
    expected = dict(line.split("=", 1) for line in info.decode().splitlines())
    expected.update(name=title, bundleID=f"com.bruu.{game}", version="0.1.0")
    lines = manifest.decode().splitlines()
    fields = dict(line.split("=", 1) for line in lines)
    if not fields.get("buildtime", "").isdigit():
        raise ValueError("Invalid buildtime")
    expected["buildtime"] = fields["buildtime"]
    if len(lines) != len(fields) or fields != expected:
        raise ValueError(f"Unexpected manifest change for {game}")
    print(f"{game} matched ARM and license, embedded {len(cart)} bytes, manifest OK")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("skywire", type=Path)
    parser.add_argument("ricochet", type=Path)
    parser.add_argument("candidates", type=Path)
    args = parser.parse_args()
    for game in DELIVERED:
        compare(game, getattr(args, game), args.candidates)
