# Delivery plan

The first end-to-end milestone is a single installed hub that downloads two original games, switches between them, preserves separate saves and launches both after a reboot without Wi-Fi.

| Phase | Deliverable | Exit check |
| --- | --- | --- |
| 1. Runtime experiments | C reference, embedded Lua and small VM, shared replay, host tests and PDX | Equivalent output on hardware. Compare frame tails, memory, load time and package cost across representative workloads. Record the decision and alternatives. |
| 2. Native engine | C input snapshot, clock, resource pools, 1-bit renderer, sprite batches, collision, sample playback and teardown | Two built-in demos switch repeatedly with stable memory. Exercise crank, buttons, sound, pause, resume and return to hub. |
| 3. Cartridge runtime | Selected adapter, versioned manifest, bounded loader, offline packer, API fixtures and diagnostics | Two games with different rules run from local data. Unsupported versions, invalid resources, timeouts and failed initialization return safely to the hub. |
| 4. Network hub | One HTTPS origin, catalog, covers, downloads, verified updates, separate saves, offline library and removal | Interrupted downloads and full storage preserve the installed game. The two-game milestone passes on device. |
| 5. Authoring | Project template, API reference, local preview, tests, pack and publish tooling, game creation instructions for Codex | A new session can build, validate and install an original game using repository instructions alone. |
| 6. Extensions | Profile-driven additions such as tilemaps, particles, synth, pathfinding, local development server and multiplayer | Each new capability has a measured cost, version, tests and a sample game. |

## Phase 1 work queue

- P1.1 Complete on host. Deterministic movement replay and native collision, particles and rendering. Produce an ARM PDX and a Linux module.
- P1.2 Verified on the first Playdate capture. CrankBench 0.2.0 adds two native batch callers, isolated Lua export, six-mode parity checks, device CSV and hardware ZIP. All six 0.2.1 device digests passed.
- P1.3 Verified on host and in one Playdate run. CrankBench 0.3.0 adds three full pursuit loops, cooldowns and respawns, an empty timer control, callback intervals, maximum and p99. All nine device digests passed. See [measurements](BENCHMARK.md).
- P1.4 Next. Build each backend alone to compare code size and total peak memory, including stacks and engine allocations. Measure cold asset load and repeated restarts. Add a recorded real crank trace and a separate interactive input check.
- P1.5 Run at least three device passes, varying order. Record any missed frame deadlines at 30 Hz and optionally 50 Hz. Prefer the simplest solution that meets the chosen game budget on hardware. If neither candidate fits, move measured hot loops into C and retest before investing in a compiler.

## Deferred choices

CrankScript, a native compiler backend, WebAssembly, public uploads and accounts are ideas. Revisit after evidence about authoring cost, safety and runtime performance. No server framework or hosting provider is required for Phase 1.
