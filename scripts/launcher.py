"""Encode the game's own 1-bit renderer output as SDK launcher assets."""
from pathlib import Path
import struct
import subprocess
import sys
import zlib


def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))


def write_png(path, width, height, data):
    stride = (width + 7) // 8
    if len(data) != height * stride:
        raise ValueError(f"Incorrect raster size for {path}")
    rows = b"".join(b"\0" + data[i:i+stride] for i in range(0, len(data), stride))
    header = struct.pack(">2I5B", width, height, 1, 0, 0, 0, 0)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                     + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


if __name__ == "__main__":
    target = Path(sys.argv[2])
    target.mkdir(exist_ok=True, parents=True)
    for name, w, h in [("card", 350, 155), ("icon", 32, 32), ("launchImage", 400, 240)]:
        write_png(target / (name + ".png"), w, h, subprocess.check_output([sys.argv[1], str(w)]))
