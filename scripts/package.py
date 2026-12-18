"""Package the Playdate hardware build for the account uploader and USB."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from release import FILES, INFO, asset, parse, validate, verify

meta = parse(INFO.read_text())
validate(meta)
pdx = Path("device") / (meta["name"] + ".pdx")
out = asset(meta)
out.parent.mkdir(exist_ok=True)
with ZipFile(out, "w", compression=ZIP_DEFLATED) as archive:
    for name in FILES:
        archive.write(pdx / name, f"{pdx.name}/{name}")
verify(out, meta)
print(out)
