"""Validate a real CrankBench 0.2 CSV without mixing host and device units."""
import csv
import sys
from pathlib import Path

FIELDS = "mode,init_us,logic_p50_us,logic_p95_us,frame_p50_us,frame_p95_us,lua_peak_bytes,digest".split(",")
MODES = ["native", "vm", "lua54", "vm_batch", "lua_batch", "lua_export"]


def read_results(path):
    with path.open(newline="", encoding="ascii") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != FIELDS:
            raise ValueError("Expected the CrankBench 0.2 device CSV in microseconds")
        rows = list(reader)
    if [row["mode"] for row in rows] != MODES:
        raise ValueError("Incomplete report or unexpected mode order")
    for row in rows:
        mode = row["mode"]
        if None in row or row["digest"] != "d23973d1":
            raise ValueError(f"{mode} has missing or extra data or a divergent digest")
        for field in FIELDS[1:-1]:
            if not (row[field] or "").isdigit():
                raise ValueError(f"{mode} has invalid {field}")
            row[field] = int(row[field])
        if (row["lua_peak_bytes"] > 0) != mode.startswith("lua"):
            raise ValueError(f"{mode} has unexpected heap accounting")
        for stage in ("logic", "frame"):
            if row[stage + "_p50_us"] > row[stage + "_p95_us"]:
                raise ValueError(f"{mode} has reversed percentiles")
        for p in ("p50", "p95"):
            if row[f"logic_{p}_us"] > row[f"frame_{p}_us"]:
                raise ValueError(f"{mode} has inconsistent frame time")
    return rows


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 scripts/check-device.py bench-020.csv")
    try:
        results = read_results(Path(sys.argv[1]))
    except (OSError, ValueError, csv.Error) as error:
        raise SystemExit(str(error))
    print("All six digests match. Times in us. lua_export excludes movement.")
    for row in results:
        print("{mode:12} logic {logic_p50_us}/{logic_p95_us}   frame {frame_p50_us}/{frame_p95_us}".format(**row))
