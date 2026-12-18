---
name: crankhub-benchmark
description: Reproduce CrankHub runtime comparisons, validate replay parity, build CrankBench and interpret host or Playdate measurements. Use for performance work and regressions.
---

# Run a comparison

1. Read docs/BENCHMARK.md. Identify workload, target and compiler. Record the revision and any local changes.
2. Start at the repository root. Check `cc --version` and `pkg-config --modversion lua5.4`, or use the pinned source build in device/README.md. Run `make clean` after changing Lua or flags.
3. Run `make test` before collecting timings. For a mismatch, use the first divergent tick in `src/host.c` to compare actors, hit counters, sparks and frame bytes in that order. Resolve correctness before updating the snapshot.
4. Run `make sanitize`. Keep sanitizer results separate from timing data. Save `make -s bench > build/results.csv`. Require 36 timed rows in total, 6 rows per mode and identical digests. Save the additional 18 pursuit runs with `make -s arena > build/arena.csv`. Require 6 runs for each backend. Compare medians of per-run percentiles separately. See tests/arena_reference.py for the independent trajectory oracle.
5. For Linux packaging, follow device/README.md and run `make smoke`. A mock timer or simulator cannot establish hardware speed. Build the hardware ZIP with `make package`. Validate a returned CSV using `python3 scripts/check-device.py <path>`. Keep device captures in a distinct file with model, OS, SDK and compiler metadata.
6. Explain what work crosses each API boundary, what remains native and what the memory counters exclude. Record gaps and next steps in docs/STATUS.md. Do not change runtime policy based on one microbenchmark.
