# Handoff · 2026-12-18

**Active phase:** P1.3 verified on hardware. CrankBench 0.3.0 build 4 remains the current runnable release. Author Bill B. and bundle ID com.bruu.crankbench. Follow [release policy](RELEASING.md) for each runnable milestone.

**Owner involvement:** Ask one to three high-level steering questions on every CrankHub prompt, including test submissions. See [AGENTS.md](../AGENTS.md). Continue independent technical work without waiting for optional answers.

**Evidence received:** Playdate 0.2.1 passed six checks. The 0.3.0 CSV passed all nine. See [results](BENCHMARK.md). For 64 enemies, Lua used 2.063 ms median frame work and 3.591 ms p99. All three pursuit cases had 20 ms median callback gaps. No additional 0.3.0 run is required now.

**Open product questions:** The owner is interested in both Lua and C. The [proposal](ARCHITECTURE.md) uses native C for the installed engine and embedded Lua for downloadable games. Clarify whether downloadable games authored entirely in C are also a priority, and which style of game should establish the performance target. A language or cartridge decision is still pending. Keep the experimental VM as a baseline.

**Next independent task:** P1.4 in [ROADMAP](ROADMAP.md). Build isolated ARM variants for C, VM and Lua. Preserve common gameplay and measure standalone binary and ELF sizes, static storage and memory highs separately. Start repeated start/stop checks and an interactive crank trace. No compiler or network loader yet.

## Verification

- `make test` passed. Six motion cases and three pursuit cases, 54 timed host runs. The 660-tick pursuit replay matched an independent oracle with 218 respawns and identical state and pixels across the runtimes.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passed. LeakSanitizer cannot inspect processes in this restricted workspace. Lua requested bytes returned to zero.
- `make package` passed using Playdate SDK 3.1.2 and ARM GCC 14.2.1. Mock Linux module tests cover early exit, CSV validation, page switching and short writes. [Setup and test guide](../device/README.md).
- `python3 scripts/check-device.py <capture>` validated the 0.3.0 hardware CSV. Total RAM and real game workloads remain open. No user-supplied capture files are committed.
