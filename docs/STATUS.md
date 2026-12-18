# Handoff · 2026-12-18

Read [VISION](VISION.md) first. The owner selected native C for the installed engine and embedded Lua for downloadable games. Aim for 50 FPS whenever possible with a 30 FPS minimum. The long-term goal is a single installed hub for independent downloads and offline play. Neither networking nor an external game loader is active yet.

**Active phase** · Start [Phase 2](ROADMAP.md#next-playable-milestone) with a provisional local cartridge design. Retain the remaining Phase 1 profiling tasks as follow-up work. CrankBench 0.4.0 build 5 adds [Blacktide](../games/blacktide/README.md) under A and keeps the nine benchmarks under B. Identity remains Bill B. and com.bruu.crankbench. Follow [release policy](RELEASING.md) for each runnable milestone.

**Owner involvement** · Ask one to three high-level steering questions on every CrankHub prompt, including test submissions. See [AGENTS.md](../AGENTS.md). Continue independent technical work without waiting for optional answers. The owner prioritizes the CrankHub engine and loadable game format. Blacktide will eventually be a roguelite with random upgrades and unlockable ships. Defer that expansion while building the hub.

**Product decisions** · Build a [playful mini-OS interface](HUB.md), pursue broad SDK coverage plus [physics, particles, animation and game AI](ARCHITECTURE.md), and produce [a cartridge and standalone Lua/C PDX in one command](GAME_BUILDS.md). These are plans. The example command and arcade concept are provisional. The owner will supply an extended Mini3D engine later. No 3D code is available yet.

**Hardware result** · The owner beat Blacktide and enjoyed it. [One photographed run](BENCHMARK.md#blacktide-on-hardware--first-completed-run) showed 50 FPS average, 50 FPS low and a maximum 20 ms callback gap. No repeat required now. Next request should exercise switching games on one installation.

**Previous evidence** · Playdate 0.2.1 passed six checks. The 0.3.0 CSV passed all nine. See [results](BENCHMARK.md). For 64 enemies, Lua used 2.063 ms median frame work and 3.591 ms p99. All three pursuit cases had 20 ms median callback gaps. No additional 0.3.0 run is required.

**Next independent task** · Extract input, fixed-step timing and session teardown from device/main.c. Keep the launcher separate from the session so the standalone entry point can use the same code. Test 100 switches between two trusted sessions on the host. Draft the [cartridge interface](CARTRIDGES.md) against these sessions and keep the format provisional. Ask the owner before freezing the format or enabling external distribution.

## Verification

- `make test` checks motion and pursuit parity, release safeguards, 30 repeated Blacktide sessions, defeat and eight seeded boss victories. Host Lua requested bytes return to zero.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passes locally. LeakSanitizer cannot inspect processes in the restricted workspace. CI runs `make sanitize` with the defaults.
- `make -j2 package` runs the mocked Linux module and builds the device ZIP with SDK 3.1.2. Smoke tests cover pause, retry, input, audio, results at simulated 25 FPS, benchmark reports and short writes. Total device RAM and performance after separating games from the engine remain open.
