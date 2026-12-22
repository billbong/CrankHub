---
name: crankhub-benchmark
description: Reproduce CrankHub runtime comparisons, validate replay parity and interpret host or Playdate measurements. Use for performance work and regressions.
---

# Compare runtimes

1. Read [setup](../../../docs/DEVELOPMENT.md#setup). Record revision, workload, target, toolchain, flags and local changes. Keep measurements separate from sanitizer runs. Run `make test sanitize` and `make -C crankbench check` first. Keep benchmark code and instrumentation in CrankBench.
2. Compare `make -s -C crankbench bench > build/results.csv` (36 rows, six motion modes) and `make -s -C crankbench arena > build/arena.csv` (18 rows, three pursuit modes). Each mode has six runs. Compare medians of per-run percentiles. Shared host speed is informational.
3. For a mismatch locate the first divergent tick in [host.c](../../../crankbench/src/bench/host.c). Compare actors, hits, sparks and frame bytes. Check pursuit against the [independent oracle](../../../crankbench/tests/arena_reference.py). Never update goldens to mask divergence. Version any workload change.
4. For targeted checks see [diagnostics](../../../crankbench/tests/targets.mk). Use `make -C crankbench check-ricochet-budget` for the synthetic frame budget, `make -C crankbench backend-sizes` or `make -C crankbench arm-sizes` for linked sizes and `make -C crankbench lua-memory-pdx` for a private instrumented player with allocator and timing logs. Static sections and Lua bytes exclude stack and other runtime allocations.
5. Run `make -C crankbench smoke` with the SDK. Install `crankbench/device/CrankBench.pdx` separately via USB. It reuses the original CrankBench bundle ID, so preserve older developer builds and records before installation. The suite starts on launch. A switches results and B restarts. Keep the device awake through all nine cases. Retrieve `Data/com.bruu.crankbench/bench-VERSION.csv` before another run overwrites it. Validate with `python3 crankbench/tests/check-device.py FILE`. Motion and pursuit digests are d23973d1 and 7f24e21b. Record OS, model, SDK and compiler. Keep mock data separate.

Frame work is in microseconds, callback gaps in milliseconds. Compare time spent in native loops, Lua and transfer separately. In the private player log, avg_fps uses active callback intervals, low_fps uses complete windows of at least one active second and max_ms is the largest interval. Check against 20 ms and 33.3 ms budgets. Vary order over at least three device passes before drawing broad conclusions.

A single 0.3.0 device capture measured 152 µs median movement logic with a Lua batch call versus 6,492 µs with Lua motion and transfer. This motivates testing native batches. Historical captures and workload details are in [the pre-cleanup benchmark notes](https://github.com/billbong/CrankHub/blob/8284899/docs/BENCHMARK.md). Report only current conclusions and gaps in the handoff.
