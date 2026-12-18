# Handoff · 2026-12-18

Read [VISION](VISION.md) first. The owner selected native C for the installed engine and embedded Lua for downloadable games. Aim for 50 FPS whenever possible with a 30 FPS minimum. The long-term goal is a single installed hub for independent downloads and offline play. Neither networking nor an external game loader is active yet.

**Active phase** · P1.4 in progress. CrankBench 0.4.0 build 5 adds [Blacktide](../games/blacktide/README.md) under A and keeps the nine benchmarks under B. Identity remains Bill B. and com.bruu.crankbench. Follow [release policy](RELEASING.md) for each runnable milestone.

**Owner involvement** · Ask one to three high-level steering questions on every CrankHub prompt, including test submissions. See [AGENTS.md](../AGENTS.md). Continue independent technical work without waiting for optional answers. Open choice for Blacktide is short score runs versus longer progression. No new direction is assumed.

**Hardware request** · Follow the [short playtest](../device/README.md#hardware-test). Get a photo of the end screen, aiming impressions and any stutter. Capture the version, model and OS if available. The frame target has yet to be verified in live play.

**Previous evidence** · Playdate 0.2.1 passed six checks. The 0.3.0 CSV passed all nine. See [results](BENCHMARK.md). For 64 enemies, Lua used 2.063 ms median frame work and 3.591 ms p99. All three pursuit cases had 20 ms median callback gaps. No additional 0.3.0 run is required.

**Next independent task** · Continue [P1.4](ROADMAP.md). Build isolated ARM variants for C, VM and Lua with a shared workload. Compare standalone binary and ELF sizes, static storage and peak memory including stacks and engine allocations. Add a bounded crank trace for repeatable testing. Use Blacktide to identify reusable engine operations and move game-specific decisions into Lua before attempting a cartridge loader. Keep VM as a benchmark control. Confirm format and distribution decisions with the owner.

## Verification

- `make test` checks motion and pursuit parity, release safeguards, 30 repeated Blacktide sessions, defeat and eight seeded boss victories. Host Lua requested bytes return to zero.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passes locally. LeakSanitizer cannot inspect processes in the restricted workspace. CI runs `make sanitize` with the defaults.
- `make -j2 package` runs the mocked Linux module and builds the device ZIP with SDK 3.1.2. Smoke tests cover pause, retry, input, audio, results at simulated 25 FPS, benchmark reports and short writes. Full device RAM and real gameplay timing remain open.
