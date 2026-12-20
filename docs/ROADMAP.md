# Delivery plan

[Product vision](VISION.md) · Native C engine and Lua games. Target 50 FPS whenever possible, with a 30 FPS minimum.

The first end-to-end milestone is a single installed hub that downloads two original games, switches between them, preserves separate saves and launches both after a reboot without Wi-Fi.

| Phase | Deliverable | Exit check |
| --- | --- | --- |
| 1. Runtime experiments | C reference, embedded Lua and small VM, shared replay, host tests and PDX | Equivalent output on hardware. Compare frame tails, memory, load time and package cost across representative workloads. Validate the approved native C and Lua split. Keep the VM as a benchmark control. |
| 2. Native engine | Shared game sessions, [playful library](HUB.md), C input snapshot, clock, resource pools, 1-bit renderer, sprite batches, collision, sample playback and teardown | Two built-in demos switch repeatedly with stable memory. Exercise crank, buttons, sound, pause, resume and return to hub. |
| 3. Cartridge runtime | Versioned manifest, bounded loader and first [one-command cartridge and standalone PDX build](GAME_BUILDS.md) | Two games with different rules run from local data. One portable test game passes the same replay in both hosts. Unsupported versions, invalid resources, timeouts and failed initialization return safely to the hub. |
| 4. Network hub | Signed GitHub and private LAN catalogs, covers, downloads, verified updates, separate saves, offline library and removal | Interrupted downloads and full storage preserve the installed game. Uninstalling either game preserves both saves. The two-game milestone passes on device. |
| 5. Authoring | Project template, API reference, local preview, tests, pack and publish tooling, game creation instructions for Codex | A new session can build, validate and install an original game using repository instructions alone. |
| 6. Extensions | Expand SDK coverage and add native physics, particles, animation and game AI. Evaluate the owner’s extended Mini3D engine when supplied | Each new capability has a measured cost, version, tests and a sample game. |

## Next playable milestone

CrankHub 0.7.0 build 8 adds [signed GitHub and Docker downloads](NETWORK.md). The owner completed Skywire via USB on hardware. The owner also confirmed a GitHub Wi-Fi installation before build 9. Version 0.8.0 reads the independent catalog branch. The host regression `make check-offline` installs Ricochet and Skywire and plays both in a fresh Linux process without HTTP. Bill confirmed offline starts of already installed Ricochet and Moonrush on build 9 without new downloads. Physical power cycling, LAN and interrupted installs remain optional device checks. Continue safe removal and isolated saves independently. A changing central catalog still needs a publisher and recovery policy.

The [experimental Skywire replay](GAME_BUILDS.md) compares rendered output, synth calls and selected Lua state for one shared payload. The trace covers loss, retry and victory with all 18 gates. Ricochet now uses the same temporary direct build through its first brick. The [local two-output command](GAME_BUILDS.md#local-builds) supports Skywire and Ricochet. Skywire and Ricochet ship in [pdx-releases](../pdx-releases/). Device testing is optional. Trusted [local Lua projects](GAME_BUILDS.md#local-lua-projects) support both outputs without registration and a [two-host preview](GAME_BUILDS.md#local-input-preview). Blacktide is a built-in example. General native C projects remain open. Keep resource handles, sample playback and on-device timings in the queue.

The owner supports non-game apps in the long term. The [voice companion](VISION.md#long-term-apps) is explicitly deferred.

## Phase 1 work queue

- P1.1 Complete on host. Deterministic movement replay and native collision, particles and rendering. Produce an ARM PDX and a Linux module.
- P1.2 Verified on the first Playdate capture. CrankBench 0.2.0 adds two native batch callers, isolated Lua export, six-mode parity checks, device CSV and hardware ZIP. All six 0.2.1 device digests passed.
- P1.3 Verified on host and in one Playdate run. CrankBench 0.3.0 adds three full pursuit loops, cooldowns and respawns, an empty timer control, callback intervals, maximum and p99. All nine device digests passed. See [measurements](BENCHMARK.md).
- P1.4 One [Blacktide](../games/blacktide/README.md) victory on hardware met the 50 FPS target. Remaining profiling can continue alongside the engine. The [isolated C and Lua pursuit links](BENCHMARK.md#isolated-arm-pursuit-sizes) cover static ARM sections. The VM remains a host control. Measure actual peak memory separately, including stacks and engine allocations. Measure cold asset load and repeated restarts. Add a recorded real crank trace and a separate interactive input check.
- P1.5 Run at least three device passes, varying order. Record any missed frame deadlines at the 50 Hz target and 30 Hz minimum during active gameplay. Profile slow frames and move measured hot loops into C. Keep game rules in Lua.

## Deferred choices

Tilemaps, synth, multiplayer, CrankScript, a native compiler backend, WebAssembly, public uploads and accounts remain candidates. Revisit after evidence about authoring cost, safety and runtime performance. No server framework or hosting provider is required for Phase 1.
