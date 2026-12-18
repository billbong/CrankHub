# Handoff · 2026-12-18

**Active phase:** 1. P1.2 complete on host and packaged as CrankBench 0.2.1 (build 3, Bill B., com.bruu.crankbench). The previous dev.crankhub.bench installation has a separate data directory. See [release policy](RELEASING.md). No runtime decision. The owner will test on a physical Playdate. Ask before committing to a runtime or language.

**Next independent task:** P1.3 in [ROADMAP](ROADMAP.md). Preserve the six-case motion test. Design a second replay with branching enemy decisions, cooldowns and spawning. Start with the C reference and test vectors. Ensure comparable loop ownership, arithmetic and observable outcomes across C, VM and Lua. Add a timer control and p99 instrumentation. Avoid building a general compiler yet.

**When hardware data arrives:** Identify the version. For 0.2.0 and 0.2.1 expect six rows and all OK. If a CSV is available run `python3 scripts/check-device.py <path>`. If a photo is available transcribe the pairs in microseconds, flag unclear digits and record the firmware if known. Compare Lua batch and VM batch to C. Lua copy excludes the movement step. Store validated device evidence separately from host results. Investigate any FAIL or crash before interpreting timings.

## Evidence

- `make test` passed. Six modes, identical state and pixels across 1,320 ticks, 36 timed runs. [Results and raw CSV](BENCHMARK.md).
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passed. LeakSanitizer cannot inspect processes in this restricted workspace. Lua requested bytes returned to zero.
- `make package` passed using Playdate SDK 3.1.2 and ARM GCC 14.2.1. Mock Linux module tests cover early exit during Lua, normal results, CSV validation and short writes. [Setup and test guide](../device/README.md).
- No graphical simulator or physical Playdate run yet. Device timing, total memory, display layout and real file I/O remain unverified.

Only trusted built-in programs run today. See [architecture](ARCHITECTURE.md) for future cartridge requirements.
