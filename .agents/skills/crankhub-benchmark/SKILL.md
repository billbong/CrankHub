---
name: crankhub-benchmark
description: Reproduce CrankHub runtime comparisons, validate replay parity and interpret host or Playdate measurements. Use for performance work and regressions.
---

# Compare runtimes

1. Read [setup](../../../docs/DEVELOPMENT.md#setup). Record revision, workload, target, toolchain, flags and local changes. Keep measurements separate from sanitizer runs. Run `make test sanitize` first.
2. Compare `make -s bench > build/results.csv` (36 rows, six motion modes) and `make -s arena > build/arena.csv` (18 rows, three pursuit modes). Each mode has six runs. Compare medians of per-run percentiles. Shared host speed is informational.
3. For a mismatch locate the first divergent tick in [host.c](../../../src/bench/host.c). Compare actors, hits, sparks and frame bytes. Check pursuit against the [independent oracle](../../../tests/bench/arena_reference.py). Never update goldens to mask divergence. Version any workload change.
4. For targeted checks see [diagnostics](../../../tests/bench/targets.mk). Use `make check-ricochet-budget` for the synthetic frame budget, `make backend-sizes` or `make arm-sizes` for linked sizes and `make lua-memory-pdx` for allocator counters. Static sections and Lua bytes exclude stack and other runtime allocations.
5. On Playdate, open Options → Benchmarks. Keep the device awake through all nine cases. Retrieve `Data/com.bruu.crankhub/bench-VERSION.csv` before another run overwrites it. Validate with `python3 tests/bench/check-device.py FILE`. Motion and pursuit digests are d23973d1 and 7f24e21b. Record OS, model, SDK and compiler. Keep mock data separate.

Frame work is in microseconds, callback gaps in milliseconds. Compare time spent in native loops, Lua and transfer separately. For games, AVG uses active callback intervals, LOW uses complete windows of at least one active second and MAX MS is the largest interval. Check against 20 ms and 33.3 ms budgets. Vary order over at least three device passes before drawing broad conclusions.

A single 0.3.0 device capture measured 152 µs median movement logic with a Lua batch call versus 6,492 µs with Lua motion and transfer. This motivates testing native batches. Historical captures and workload details are in [the pre-cleanup benchmark notes](https://github.com/billbong/CrankHub/blob/8284899/docs/BENCHMARK.md). Report only current conclusions and gaps in the handoff.
