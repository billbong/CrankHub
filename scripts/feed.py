"""Reproduce the static Playdate feed. Signing keys live outside the repository."""
import argparse
import base64
import hashlib
from pathlib import Path
import subprocess
import tempfile

from cartridge import HEADER, products


def render():
    lines = [b"CRANKHUB1\n"]
    payloads = {}
    for path, data in products():
        title = HEADER.unpack_from(data)[6].rstrip(b"\0")
        digest = hashlib.sha512(data).hexdigest().encode()
        lines.append(b"|".join([path.name.encode(), title, str(len(data)).encode(), digest]) + b"\n")
        payloads[path.name + ".txt"] = base64.b64encode(data) + b"\n"
    if not 1 <= len(payloads) <= 6 or len(payloads) != len(lines) - 1:
        raise ValueError("Expected 1..6 distinct filenames")
    return b"".join(lines), payloads


def openssl(*args):
    return subprocess.check_output(["openssl", *args])


def assemble(key=None):
    body, files = render()
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        msg, sig, pub = root / "index", root / "signature", root / "public"
        msg.write_bytes(body)
        prefix = bytes.fromhex("302a300506032b6570032100")
        if key:
            public = openssl("pkey", "-in", key, "-pubout", "-outform", "DER")
            if len(public) != len(prefix) + 32 or not public.startswith(prefix):
                raise ValueError("Expected Ed25519 key")
            signature = openssl("pkeyutl", "-sign", "-rawin", "-inkey", key, "-in", msg)
        else:
            envelope = Path("feed/index.txt").read_bytes().split(b"\n", 2)
            public = prefix + bytes.fromhex(envelope[0].decode())
            signature = bytes.fromhex(envelope[1].decode())
        pub.write_bytes(public)
        sig.write_bytes(signature)
        openssl("pkeyutl", "-verify", "-rawin", "-pubin", "-inkey", pub, "-keyform", "DER",
                "-in", msg, "-sigfile", sig)
    pk = public[-32:]
    files["index.txt"] = pk.hex().encode() + b"\n" + signature.hex().encode() + b"\n" + body
    pin = "/* Generated public verification key. */\n" + ",".join(map(str, pk)) + "\n"
    return files, pin


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--sign", type=Path, help="offline Ed25519 PEM key")
    cli.add_argument("--output", type=Path, default=Path("feed"))
    cli.add_argument("--pin", action="store_true", help="also change the device trust anchor")
    args = cli.parse_args()
    files, pin = assemble(args.sign)
    keyfile = Path("src/feed_key.inc")
    args.output.mkdir(parents=True, exist_ok=True)
    for name, data in files.items():
        dest = args.output / name
        if args.sign:
            dest.write_bytes(data)
        elif dest.read_bytes() != data:
            raise ValueError(f"{dest} differs from tested inputs")
    if args.sign and args.pin:
        keyfile.write_text(pin)
    if not args.sign and keyfile.read_text() != pin:
        raise ValueError("Sample signing key does not match the device")
    print("Publisher fingerprint", hashlib.sha512(files["index.txt"][:64]).hexdigest()[:24].upper())
