"""Check 0.2 and 0.3 device captures. Preserve the units in the header."""
import csv
import sys
from pathlib import Path

MOTION = ["native", "vm", "lua54", "vm_batch", "lua_batch", "lua_export"]
PURSUIT = ["ai_c", "ai_vm", "ai_lua"]
LEGACY = "mode,init_us,logic_p50_us,logic_p95_us,frame_p50_us,frame_p95_us,lua_peak_bytes,digest".split(",")
STATS = ["p50", "p95", "p99", "max"]
METRICS = ["empty", "logic", "sync", "frame", "gap"]
FIELDS = ["mode", "init_us"] + [
    f"{key}_{p}_{'ms' if key == 'gap' else 'us'}" for key in METRICS for p in STATS
] + ["lua_peak_bytes", "digest"]


def read_results(path):
    with path.open(newline="", encoding="ascii") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames not in (FIELDS, LEGACY):
            raise ValueError("Unexpected device CSV layout")
        legacy = reader.fieldnames == LEGACY
        rows = list(reader)
    if [row["mode"] for row in rows] != (MOTION if legacy else MOTION + PURSUIT):
        raise ValueError("Incomplete report or unexpected mode order")
    for row in rows:
        mode = row["mode"]
        digest = "d23973d1" if mode in MOTION else "7f24e21b"
        if None in row or row["digest"] != digest:
            raise ValueError(f"{mode} has missing or extra data or a divergent digest")
        for field in reader.fieldnames[1:-1]:
            if not (row[field] or "").isdigit():
                raise ValueError(f"{mode} has invalid {field}")
            row[field] = int(row[field])
        if (row["lua_peak_bytes"] > 0) != ("lua" in mode):
            raise ValueError(f"{mode} has unexpected heap accounting")
        percentiles = STATS[:2] if legacy else STATS
        for stage in (["logic", "frame"] if legacy else METRICS):
            unit = "ms" if stage == "gap" else "us"
            series = [row[f"{stage}_{p}_{unit}"] for p in percentiles]
            if series != sorted(series):
                raise ValueError(f"{mode} has reversed {stage} percentiles")
        for p in percentiles:
            if row[f"logic_{p}_us"] > row[f"frame_{p}_us"]:
                raise ValueError(f"{mode} has inconsistent frame time")
    return rows


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 crankbench/tests/check-device.py bench-VERSION.csv")
    try:
        results = read_results(Path(sys.argv[1]))
    except (OSError, ValueError, csv.Error) as error:
        raise SystemExit(str(error))
    print(f"All {len(results)} digests match. Times in us. lua_export excludes movement.")
    for row in results:
        print("{mode:12} logic {logic_p50_us}/{logic_p95_us}   frame {frame_p50_us}/{frame_p95_us}".format(**row))
        if "frame_p99_us" in row:
            print("             frame p99/max {frame_p99_us}/{frame_max_us}   gap p99 {gap_p99_ms} ms".format(**row))
