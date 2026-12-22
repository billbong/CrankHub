"""Check the replay and the CSV contract without imposing host speed thresholds."""
import csv
import subprocess
import sys
from collections import Counter

binary = sys.argv[1]
summary = subprocess.check_output([binary, "--verify"], text=True).strip()
if summary != "identical_frames=1320 hits=7625 digest=d23973d1":
    raise SystemExit(f"Unexpected replay: {summary}")
rows = list(csv.DictReader(subprocess.check_output([binary], text=True).splitlines()))
pairs = Counter((int(r["repeat"]), r["mode"]) for r in rows)
if pairs != Counter((i, m) for i in range(6) for m in ("native", "lua54", "vm", "vm_batch", "lua_batch", "lua_export")):
    raise SystemExit("Missing or repeated benchmark run")
for row in rows:
    if row["digest"] != "d23973d1" or (int(row["lua_peak_bytes"]) > 0) != row["mode"].startswith("lua"):
        raise SystemExit(f"Unexpected digest or Lua heap: {row}")
    for stage in ("logic", "frame"):
        if not 0 <= int(row[stage + "_p50_ns"]) <= int(row[stage + "_p95_ns"]):
            raise SystemExit(f"Invalid percentiles: {row}")
print(summary, "csv_runs=36")

expected = subprocess.check_output([sys.executable, "crankbench/tests/arena_reference.py"], text=True).strip()
observed = subprocess.check_output([binary, "--verify-arena"], text=True).strip()
if observed != expected:
    raise SystemExit(f"Arena mismatch: {observed} vs {expected}")
rows = list(csv.DictReader(subprocess.check_output([binary, "--arena"], text=True).splitlines()))
if Counter((int(r["repeat"]), r["mode"]) for r in rows) != Counter(
        (i, m) for i in range(6) for m in ("ai_c", "ai_vm", "ai_lua")):
    raise SystemExit("Missing or repeated arena run")
for row in rows:
    if row["digest"] != expected.split("=")[-1] or (int(row["lua_peak_bytes"]) > 0) != (row["mode"] == "ai_lua"):
        raise SystemExit(f"Unexpected arena digest or Lua heap: {row}")
    for stage in ("empty", "logic", "sync", "frame"):
        times = [int(row[f"{stage}_{p}_ns"]) for p in ("p50", "p95", "p99", "max")]
        if times != sorted(times):
            raise SystemExit(f"Invalid percentiles: {row}")
print(observed, "arena_runs=18")
