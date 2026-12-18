"""Generate a second valid publisher for the mock HTTP test only."""
from pathlib import Path
from tempfile import TemporaryDirectory

from feed import assemble, openssl


with TemporaryDirectory() as work:
    key = Path(work) / "publisher.pem"
    openssl("genpkey", "-algorithm", "Ed25519", "-out", key)
    files, _ = assemble(key)
    Path("build/custom-index.txt").write_bytes(files["index.txt"])
