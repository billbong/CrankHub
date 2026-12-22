"""Package the Playdate hardware build for the account uploader and USB."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
from release import FILES, INFO, asset, parse, validate, verify


def package(pdx, out, meta):
    validate(meta)
    out.parent.mkdir(exist_ok=True, parents=True)
    # A missing input, failed write or stale build must leave a good ZIP intact.
    with TemporaryDirectory(dir=out.parent) as tmp:
        candidate = Path(tmp) / out.name
        with ZipFile(candidate, "x", compression=ZIP_DEFLATED) as archive:
            for name in FILES:
                archive.write(pdx / name, f"{pdx.name}/{name}")
        verify(candidate, meta)
        candidate.replace(out)


if __name__ == "__main__":
    meta = parse(INFO.read_text())
    out = asset(meta)
    package(Path("device") / (meta["name"] + ".pdx"), out, meta)
    print(out)
