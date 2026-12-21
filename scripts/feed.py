"""Build the immutable development catalog and its Hub SHA-512 pin."""
import argparse
import base64
import hashlib
from pathlib import Path

from cartridge import HEADER, products

INDEX = "dev-1.txt"
# Preserve the existing save path prefix as an opaque namespace.
NAMESPACE = b"5fcd3034e9781f5fef76587aaefdfa6b114c294741f32ea168631308700b2a4c"


def render(packages, namespace=NAMESPACE):
    lines = [namespace + b"\nCRANKDEV1\n"]
    payloads = {}
    for path, data in packages:
        title = HEADER.unpack_from(data)[6].rstrip(b"\0")
        digest = hashlib.sha512(data).hexdigest().encode()
        lines.append(b"|".join([path.name.encode(), title, str(len(data)).encode(), digest]) + b"\n")
        payloads[path.name + ".txt"] = base64.b64encode(data) + b"\n"
    if not 1 <= len(payloads) <= 6 or len(payloads) != len(lines) - 1:
        raise ValueError("Expected 1..6 distinct filenames")
    return b"".join(lines), payloads


def pin(index):
    if len(index) > 1400:
        raise ValueError("Catalog exceeds Hub limit")
    return "{" + ",".join(map(str, hashlib.sha512(index).digest())) + "},\n"


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--write", action="store_true", help="refresh the development snapshot")
    args = cli.parse_args()
    index, files = render(products())
    files[INDEX] = index
    outputs = {Path("feed") / name: data for name, data in files.items()}
    outputs[Path("src/feed_pins.inc")] = pin(index).encode()
    if args.write:
        for name, data in files.items():
            dest = Path("feed") / name
            if dest.exists() and dest.read_bytes() != data:
                raise ValueError(f"{dest} changed. Use a fresh snapshot or game revision.")
    for path, data in outputs.items():
        if args.write:
            path.write_bytes(data)
        elif path.read_bytes() != data:
            raise ValueError(f"{path} differs from the development snapshot")
    print(INDEX, hashlib.sha512(index).hexdigest())
