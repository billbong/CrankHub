# Handoff · 2026-12-18

Read [VISION](VISION.md) and [AGENTS.md](../AGENTS.md) first. Ask the owner one to three high-level steering questions on every CrankHub prompt, including test submissions. Avoid repeating settled questions.

## Active work

CrankHub 0.6.0 build 7 adds the first [USB cartridge prototype](CARTRIDGES.md) to the [arcade](HUB.md). Blacktide and Moonshift stay built in. Skywire and Moonrush ship as separate Lua games with stamps. The startup scan checks local data, and launching revalidates the selected file. Local packages are unsigned and only for trusted projects. Keep author Bill B., bundle ID com.bruu.crankhub and the [release policy](RELEASING.md).

**Hardware request** · Follow the [USB playtest](../device/README.md#hardware-test). Confirm four cabinets after copying two files, launch both and photograph Skywire results. The 50 FPS target and 30 FPS minimum are unverified on this version. The [previous victory](BENCHMARK.md#blacktide-on-hardware--first-completed-run) was in CrankBench.

**Owner decisions** · First self-host the development catalog, then use one central CrankHub catalog. No running service or network client yet. Pip stays as is. Non-game apps are a future goal. The owner deferred microphone, streaming and the optional Codex companion. Keep engine and game packaging ahead of Blacktide's roguelite expansion. The owner's extended Mini3D source will come later.

**Next independent task** · Use the [standalone build plan](GAME_BUILDS.md) to produce a direct-launch Skywire PDX and .crank file from a single payload. Compare inputs, frame and score output across hosts. Keep the USB format provisional. Plan authenticated staged updates with recovery and a measured resource budget. Ask before freezing formats or enabling an external service. Earlier work on sample playback, shared resource handles, save isolation and device memory remains open.

## Verification

- `make test` covers package limits and corruption, two USB games including victories, defeats and retries, 100 built-in switches, benchmark parity, catalog checks and release rules.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passes locally. LeakSanitizer cannot inspect processes in this restricted workspace. Lua requested bytes return to zero. CI runs `make sanitize` with defaults.
- `make -j2 package` builds with SDK 3.1.2 and runs the packaged Linux module with mock SDK callbacks. Tests include data scans, partial reads, missing files, read errors, sound cleanup, benchmark reports and short writes. It also generates the static catalog. `make catalog` stages it alone.
- `./build/test-hub --frames` captures the library and game renders. Host rendering and mock clocks cannot establish actual Playdate performance.
