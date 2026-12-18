# Handoff · 2026-12-18

Read [VISION](VISION.md) and [AGENTS.md](../AGENTS.md) first. Ask the owner one to three high-level steering questions on every CrankHub prompt, including test submissions. Avoid repeating decisions already recorded here.

## Active work

[Phase 2](ROADMAP.md#next-playable-milestone) · CrankHub 0.5.0 build 6 is the first [offline arcade](HUB.md), with Pip, animated launcher and library art, Blacktide, Moonshift, sound and motion options and nine benchmarks. It installs alongside CrankBench. Use Bill B. and com.bruu.crankhub and follow [release policy](RELEASING.md). The two games are trusted and embedded. No external package loader or networking exists.

**Next independent task** · Use [Moonshift](../games/moonshift/README.md) to test bounded Lua memory and instruction limits before external loading. Verify timeout, allocation failure and cleanup in host tests. Replace hardwired bindings with a versioned subset and validate a provisional [local cartridge](CARTRIDGES.md) on the host. Keep one game payload for [both build targets](GAME_BUILDS.md). Ask before freezing the format or enabling external distribution. Remaining Phase 2 work includes sample playback, shared resource handles and hardware memory profiling.

**Hardware request** · Follow the [short playtest](../device/README.md#hardware-test). Check crank and D-pad selection, dock pause, game switching and a photo of the Moonshift result screen. The target is 50 FPS, minimum 30. The earlier [Blacktide victory](BENCHMARK.md#blacktide-on-hardware--first-completed-run) met 50 FPS on CrankBench. This new release has no hardware measurements yet.

**Owner decisions** · Prioritize the engine and loadable game format. Keep the playful mini-OS identity. Pursue broad SDK coverage plus native physics, particles, animation and game AI. The owner's extended Mini3D source will come later. Blacktide can grow into a roguelite with random upgrades and unlockable ships after the hub. Non-game apps are a future goal. The owner explicitly deferred the voice companion. No microphone, streaming or Codex integration work now.

## Verification

- `make test` covers 100 host session switches, crank wraparound, framebuffer clipping, pause and retry, winning and losing both games, Lua errors, replay parity and release packaging rules.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passes locally. LeakSanitizer cannot inspect processes in this restricted workspace. Lua requested bytes return to zero across switches. CI runs `make sanitize` with defaults.
- `make -j2 package` builds with SDK 3.1.2 and runs the packaged Linux module with mock SDK callbacks including 100 game launches, synth cleanup, simulated 25 FPS, benchmark reports and short writes. The ZIP verifier checks launcher art and metadata.
- `./build/test-hub --frames` captures the boot screen, library and Moonshift frames for visual review. Host timing and mock clocks cannot establish hardware performance.
