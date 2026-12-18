# Delivery plan

[Product vision](VISION.md) · Native C engine and Lua games. Target 50 FPS whenever possible, with a 30 FPS minimum.

The first end-to-end milestone is a single installed hub that downloads two original games, switches between them, preserves separate saves and launches both after a reboot without Wi-Fi.

| Phase | Deliverable | Exit check |
| --- | --- | --- |
| 1. Runtime experiments | C reference, embedded Lua and small VM, shared replay, host tests and PDX | Equivalent output on hardware. Compare frame tails, memory, load time and package cost across representative workloads. Validate the approved native C and Lua split. Keep the VM as a benchmark control. |
| 2. Native engine | Shared game sessions, [playful library](HUB.md), C input snapshot, clock, resource pools, 1-bit renderer, sprite batches, collision, sample playback and teardown | Two built-in demos switch repeatedly with stable memory. Exercise crank, buttons, sound, pause, resume and return to hub. |
| 3. Cartridge runtime | Versioned manifest, bounded loader and first [one-command cartridge and standalone PDX build](GAME_BUILDS.md) | Two games with different rules run from local data. One portable test game passes the same replay in both hosts. Unsupported versions, invalid resources, timeouts and failed initialization return safely to the hub. |
| 4. Network hub | One HTTPS origin, catalog, covers, downloads, verified updates, separate saves, offline library and removal | Interrupted downloads and full storage preserve the installed game. The two-game milestone passes on device. |
| 5. Authoring | Project template, API reference, local preview, tests, pack and publish tooling, game creation instructions for Codex | A new session can build, validate and install an original game using repository instructions alone. |
| 6. Extensions | Expand SDK coverage and add native physics, particles, animation and game AI. Evaluate the owner’s extended Mini3D engine when supplied | Each new capability has a measured cost, version, tests and a sample game. |

## Next playable milestone

CrankHub 0.6.0 build 7 adds [local USB packages](CARTRIDGES.md) and runtime limits to the 0.5.0 arcade. The two built-in games remain available offline. Skywire and Moonrush exercise independent game logic and artwork. Check the device install, interrupted copy handling and memory on hardware.

Next, reuse one validated payload for the [standalone and cartridge builds](GAME_BUILDS.md). Replay both hosts with identical inputs. Keep resource handles, persistent saves, sample playback and on-device timings in the queue. The development catalog can be staged locally. Plan the first network test for one self-hosted origin, then a central catalog later. Confirm the origin and publisher trust model first.

The owner supports non-game apps in the long term. The [voice companion](VISION.md#long-term-apps) is explicitly deferred.

## Phase 1 work queue

- P1.1 Complete on host. Deterministic movement replay and native collision, particles and rendering. Produce an ARM PDX and a Linux module.
- P1.2 Verified on the first Playdate capture. CrankBench 0.2.0 adds two native batch callers, isolated Lua export, six-mode parity checks, device CSV and hardware ZIP. All six 0.2.1 device digests passed.
- P1.3 Verified on host and in one Playdate run. CrankBench 0.3.0 adds three full pursuit loops, cooldowns and respawns, an empty timer control, callback intervals, maximum and p99. All nine device digests passed. See [measurements](BENCHMARK.md).
- P1.4 One [Blacktide](../games/blacktide/README.md) victory on hardware met the 50 FPS target. Remaining profiling can continue alongside the engine. Build each backend alone to compare code size and total peak memory, including stacks and engine allocations. Measure cold asset load and repeated restarts. Add a recorded real crank trace and a separate interactive input check.
- P1.5 Run at least three device passes, varying order. Record any missed frame deadlines at the 50 Hz target and 30 Hz minimum during active gameplay. Profile slow frames and move measured hot loops into C. Keep game rules in Lua.

## Deferred choices

Tilemaps, synth, a local development server, multiplayer, CrankScript, a native compiler backend, WebAssembly, public uploads and accounts remain candidates. Revisit after evidence about authoring cost, safety and runtime performance. No server framework or hosting provider is required for Phase 1.
