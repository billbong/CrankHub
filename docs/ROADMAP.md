# Delivery plan

[Product vision](VISION.md) · Native C engine and Lua games. Target 50 FPS whenever possible, with a 30 FPS minimum.

**Bill’s delivery order** · Build 19 adds [Sungrid](../games/sungrid/README.md) to the downloadable catalog. Prioritize sprites and collision next, ahead of grouping library entries. This sequence leaves the 1.0 scope open.

**Before final release or dynamic hosting** · Restore publisher signing and verify migration of existing saves and offline evidence. Agree with Bill on custody, recovery and update policy. Consider a Docker service on Bill’s server. The development mirror is static. No deployment has been approved.

The first end-to-end milestone is a single installed hub that downloads two original games, switches between them, preserves separate saves and launches both after a reboot without Wi-Fi.

| Phase | Deliverable | Exit check |
| --- | --- | --- |
| 1. Runtime experiments | C reference, embedded Lua and small VM, shared replay, host tests and PDX | Equivalent output on hardware. Compare frame tails, memory, load time and package cost across representative workloads. Validate the approved native C and Lua split. Keep the VM as a benchmark control. |
| 2. Native engine | Shared game sessions, [playful library](HUB.md), C input snapshot, clock, resource pools, 1-bit renderer, sprite batches, collision, sample playback and teardown | Two built-in demos switch repeatedly with stable memory. Exercise crank, buttons, sound, pause, resume and return to hub. |
| 3. Cartridge runtime | Versioned manifest, bounded loader and first [one-command cartridge and standalone PDX build](GAME_BUILDS.md) | Two games with different rules run from local data. One portable test game passes the same replay in both hosts. Unsupported versions, invalid resources, timeouts and failed initialization return safely to the hub. |
| 4. Network hub | Build-pinned GitHub and private LAN catalogs, covers, downloads, verified updates, separate saves, offline library and removal | Interrupted downloads and full storage preserve the installed game. Uninstalling either game preserves both saves. The two-game milestone passes on device. |
| 5. Authoring | Project template, API reference, local preview, tests, pack and publish tooling, game creation instructions for Codex | A new session can build, validate and install an original game using repository instructions alone. |
| 6. Extensions | Expand SDK coverage and add native physics, particles, animation and game AI. Evaluate the owner’s extended Mini3D engine when supplied | Each new capability has a measured cost, version, tests and a sample game. |

## Proposed scope for 1.0

This is a working proposal for Bill to review. The phase table describes the longer-term vision. The checks below are proposals, not new release requirements.

### Baseline at 0.11.0 build 13

- The [downloader](../device/download.c) offers GET or INSTALLED for each filename. Six external slots include USB games and older revisions. The library has no removal menu. A delisted game stays installed.
- Official games with verified evidence share one best score and one optional highest unlock across compatible revisions of the same game. [Reinstall tests](../tests/save_update.py) move files in temporary storage and exercise the real downloader and launcher. They cover failed writes and retry. USB games without evidence remain playable without protected progress.
- The [Lua runtime](../src/cart.c) supplies a fixed update and draw loop, crank angle, A presses, D-pad axes, shapes, text, stamps, sound cues, score and `milestone()`. Games define unlock meanings. The [API and limits](CARTRIDGES.md) cover a subset of the broader SDK ambitions in the vision.
- Trusted local Lua projects already produce a cartridge and a standalone test PDX. Relay demonstrates progress locally. The public catalog offers Skywire and Ricochet. [Blacktide](GAME_BUILDS.md#blacktide-native-development-pdx) demonstrates C linked into the Hub or a separate PDX. Downloaded games use Lua. Native services must ship in the installed binary.

### Progress since the baseline

Build 14 implements the [32 MiB disk budget](NETWORK.md#download-space) and distinguishes slot, quota, inventory and staging failures. Offline recovery tests cover Ricochet updates. Build 15 adds [automatic backup and restart](ARCHITECTURE.md#cartridge-save-continuity) for confirmed checksum damage on the exact verified build and retries failed checkpoints. Build 16 adds [per-revision removal](HUB.md#removing-a-cartridge) and offline reinstall checks. Build 17 distinguishes new, newer, installed and older catalog revisions. Options shows current game usage and slots. Build 18 covers cancelled and interrupted transfers, offline replay and explicit retry from byte zero. These decisions do not freeze the 1.0 scope.

### Proposed steps and acceptance checks

1. **Manage games from the library.** Show revision, installed status and available updates. Identify the selected game before removal and explain that saves remain. Cancel must leave all files unchanged. Confirm must free the expected slots, refresh selection and leave other games playable. Reinstall via the menu, restart offline and verify the same best and unlock. Save deletion always requires a separate explicit action.
2. **Recover from a failed update.** Test six occupied slots separately from running out of disk space during staging, activation or play. Give an actionable message for each. Cancel a transfer and interrupt a replacement. Reopen offline with the last working revision and unchanged save. Free space, retry, then verify one active record and no HTTP requests during offline play. Extend `make check-offline` and `make check-save-update` through the real menu.
3. **Ship a reproducible Lua example.** From a clean checkout, follow the [author guide](GAME_BUILDS.md) to build `make local-game GAME=relay`, replay input with `make check-preview` on a fresh project and verify Relay with `make check-relay`. Compare cartridge bytes with the embedded payload. Install a pinned test revision through a disposable catalog, unlock a stage and resume after updating. Document the handoff from local test IDs to reviewed distribution, including the standalone game's separate storage.
4. **Define the supported author API.** Document each input, return value, resource limit and failure behavior with a runnable example. Test unsupported calls and budget overruns for a clean return to the library. Use `make check-blacktide` to keep the linked C example reproducible. Measure the cost of any proposed native service before adding it.

Keep [automated release checks](RELEASING.md) separate from optional Playdate observations. Record physical power cycles, interrupted Wi-Fi, frame times and memory measurements by build. A fresh host process tests offline reopening only. Missing hardware observations never block publication.

### Questions for Bill

- Should the library show one entry per verified game with older revisions under Details, or separate entries? One entry reduces clutter but needs an explicit cleanup screen.
- Should Relay become a public catalog example or remain a local tutorial? Publishing would let players try progress recovery without developer tools.
- Should 1.0 stabilize the existing Lua surface or include a first native service such as sprite batching? Stabilizing first keeps the compatibility and performance tests smaller.

### Options after 1.0

Consider asset handles, sample playback, collision, physics, particles and animation in response to demonstrated game needs. A general standalone C project template could follow the linked Blacktide example. Native downloads are outside this plan.

## Next playable milestone

CrankHub 0.7.0 build 8 adds [signed GitHub and Docker downloads](NETWORK.md). The owner completed Skywire via USB on hardware. The owner also confirmed a GitHub Wi-Fi installation before build 9. Version 0.8.0 reads the independent catalog branch. The host regression `make check-offline` installs Ricochet and Skywire and plays both in a fresh Linux process without HTTP. Bill confirmed offline starts of already installed Ricochet and Moonrush on build 9 without new downloads. Physical power cycling, LAN and interrupted installs remain optional device checks. Keep removal and save isolation covered during library changes. A changing central catalog still needs a publisher and recovery policy.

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
