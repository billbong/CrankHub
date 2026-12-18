# Handoff · 2026-12-18

**Active phase:** P1.3 tested on host and packaged as CrankBench 0.3.0, build 4. Author Bill B. and bundle ID com.bruu.crankbench. Follow [release policy](RELEASING.md) for every runnable milestone.

**Evidence received:** The first physical Playdate run, 0.2.1, passed all six checks. The screenshot matched the validated CSV. [Results and interpretation](BENCHMARK.md) support a native batch API. The owner has not chosen a final runtime. Consult them before committing to one.

**Next hardware input:** Ask for one 0.3.0 CSV or a photo of the Pursuit table. Check `python3 scripts/check-device.py <path>`. Expect six motion and three pursuit rows. Compare timer probes, logic, sync, frame and callback gaps. Investigate failed digests before timing. If a capture arrives, record the derived measurements and version separately from host observations. Keep private captures out of Git.

**Next independent task:** P1.4 in [ROADMAP](ROADMAP.md). Build isolated ARM variants for C, VM and Lua. Preserve common gameplay and measure standalone binary and ELF sizes, static storage and memory highs separately. Start repeated start/stop checks and an interactive crank trace. No compiler or network loader yet.

## Verification

- `make test` passed. Six motion cases and three pursuit cases, 54 timed host runs. The 660-tick pursuit replay matched an independent oracle with 218 respawns and identical state and pixels across the runtimes.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passed. LeakSanitizer cannot inspect processes in this restricted workspace. Lua requested bytes returned to zero.
- `make package` passed using Playdate SDK 3.1.2 and ARM GCC 14.2.1. Mock Linux module tests cover early exit, CSV validation, page switching and short writes. [Setup and test guide](../device/README.md).
- No graphical simulator or physical Playdate run of 0.3.0 yet. Real device pacing, tail timing, new display and total RAM remain unverified.
