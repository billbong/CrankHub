"""Reproduce local test feeds. Publication reads the current catalog branch."""
import base64
import hashlib
from pathlib import Path

from cartridge import HEADER, products, runtime

INDEX = "runtime.txt"
PREVIOUS = "library.txt"
LEGACY = "live.txt"
LIMIT = 20
LAN = "dev-1.txt"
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
    ids = {name.split("-")[0] for name in payloads}
    if not 1 <= len(ids) <= LIMIT or len(ids) != len(lines) - 1:
        raise ValueError("Expected 1..20 distinct game IDs")
    return b"".join(lines), payloads


def legacy(packages):
    body, files = render(packages)
    body = body.replace(b"CRANKDEV1", b"CRANKDEV2", 1)
    index = body + hashlib.sha512(body).hexdigest().encode() + b"\n"
    if len(index) > 4096:
        raise ValueError("Catalog exceeds Hub limit")
    return index, files


def row(path, data, ref="-"):
    body, _ = render([(path, data)])
    return f"{runtime(data)}|{ref}|".encode() + body.splitlines()[2]


def live(packages, history=None):
    packages = list(packages)
    _, files = render(packages)
    lines = [NAMESPACE, b"CRANKDEV3"]
    for path, data in packages:
        lines.append(row(path, data))
        lines.extend((history or {}).get(path.name.split("-")[0], []))
    body = b"\n".join(lines) + b"\n"
    index = body + hashlib.sha512(body).hexdigest().encode() + b"\n"
    if len(index) > 13312:
        raise ValueError("Runtime catalog exceeds Hub limit")
    return index, files


def pin(index):
    if len(index) > 1400:
        raise ValueError("Catalog exceeds Hub limit")
    return "{" + ",".join(map(str, hashlib.sha512(index).digest())) + "},\n"


if __name__ == "__main__":
    packages = list(products())
    index, files = render(packages)
    files[LAN] = index
    files[INDEX] = live(packages)[0]
    files[PREVIOUS] = legacy(packages)[0]
    files[LEGACY] = legacy(packages[:6])[0]
    for name, data in files.items():
        if (Path("feed") / name).read_bytes() != data:
            raise ValueError(f"{name} differs from the local test fixture")
    if Path("src/feed_pins.inc").read_bytes() != pin(index).encode():
        raise ValueError("LAN snapshot mismatch")
    print("Checked local catalog fixtures")
