# Handoff · 2026-12-18

Read [VISION](VISION.md) and [AGENTS.md](../AGENTS.md) first. Ask one to three high-level steering questions per CrankHub prompt, including test submissions. Avoid repeating settled questions.

## Active work

CrankHub 0.7.0 build 8 introduces [GitHub HTTPS snapshots and a private Docker LAN mirror](NETWORK.md). The owner approved both. Existing trusted [USB games](CARTRIDGES.md) still work. Ricochet is a separate download for devices with Moonrush and Skywire already installed. No automatic background requests. No persistent server provisioned. The public snapshot uses a one-time demo key. A private publisher can add games without another app build. Keep Bill B., com.bruu.crankhub and the [release policy](RELEASING.md).

**Hardware feedback** · The owner confirmed a successful Wi-Fi installation from GitHub on his Playdate. He recalls a minimum around 49 FPS. The build, game, test setup and exact value are unconfirmed. This is separate from the earlier [USB Skywire result](BENCHMARK.md#skywire-on-hardware--usb-cartridge). Offline relaunch, LAN and interrupted transfers remain open.

**Storage inventory (build 8)** · [Cartridges](../src/cart.c) have no save/load API. [Device file access](../device/main.c) reads installed games and writes a benchmark CSV. [Downloads](../device/download.c) stage and rename packages. The [parser](../src/package.c) checks ID and revision against the filename, but installed packages carry no authenticated publisher identity. The owner confirmed that uninstalling a cartridge keeps its save. Deletion requires a separate explicit action. [Save identity across revisions and publishers](ARCHITECTURE.md#open-question-for-cartridge-saves) remains open.

**Next independent task** · Test custom publisher acceptance and recovery on device. Plan safe in-app removal and per-game saves. For the [dual build](GAME_BUILDS.md), verify internal state parity before generalizing beyond Skywire. The format is provisional. Get owner agreement on production publisher custody and central hosting before deployment. Keep Pip local. The owner deferred microphone, streaming, the Codex companion and Mini3D integration. Prioritize the engine over Blacktide expansion.

## Cloud verification on the 0.7.0 baseline

From `7304261`, run `export PLAYDATE_SDK_LICENSE_ACCEPTED=yes` after license acceptance and `source scripts/setup-linux.sh`. Host tests and sanitizers below passed before and after the [custom publisher test](../tests/custom_feed.py). Each `make download-test` signs the sample catalog with a temporary key. The mock rejects this catalog on GitHub, cancels LAN verification, then reopens and installs Ricochet after confirmation (24 connections, three installs total). Check the displayed fingerprint on hardware. See the [prioritized backlog](BACKLOG.md).

The [workspace ARM setup](../device/README.md#workspace-only-arm-tools-on-debian-13-amd64) resolved the missing compiler. On test branch commit `9173ed0` (unchanged device sources from `v0.7.0`, build 8), `make -j2 package` passed twice with SDK 3.1.2 and GCC 14.2.1, including a fresh source tree. Both builds produced identical 124,359-byte ARM `pdex.bin` files. The Linux module passed twice per build with mock callbacks and rejected the short report. `python3 scripts/release.py check` and `unzip -t build/CrankHub-0.7.0.zip` passed. No release was published. Docker, sideloading and physical Wi-Fi remain untested in this run.

## Verification

Run `make qa-showcases` locally after [Linux setup](../device/README.md#linux-x86-64-build) with host Lua 5.4, the Playdate SDK and ARM GCC with newlib. It checks Moonrush and Ricochet, then runs the Skywire startup and direct PDX replay below, including hub smoke tests. The first failing step stops the run.

A private Skywire experiment on `350af8f` embedded the checked 3,359-byte package in a separate SDK 3.1.2 PDX. The same bytes were found in the ARM ELF and Linux module. Two runs matched all 601 framebuffers between the packaged hub and direct Linux modules using mock SDK callbacks (seed 1000, initial angle 90, then 600 steps at 20 ms, angle `3*i % 360`, A when `i % 130 == 9`, starting at i=1). The original proof compared rendered output only. The current test also compares synth calls. Before adding audio, it caught the missing 110 Hz boost at frame 9. With the direct synth enabled, all 601 framebuffers and seven gameplay notes matched. No audible output, device timing or internal state comparison was verified. The direct host now handles pause and control help locally. The current replay accounts for the different footer and verifies retry after loss, including shield input. The hub keeps its original B behavior. The [opt-in reproduction](GAME_BUILDS.md#experimental-skywire-replay) now runs with `python3 tests/skywire/check.py`. Its temporary PDX has a test-only ID and is discarded after use.

[Checked cartridge builds](CARTRIDGES.md#check-startup-before-replacing-a-package) now run via `make check-game GAME=skywire`. Skywire, Moonrush and Ricochet passed on the host. `make test` covers retaining a working package after initialization, first draw or update failure. This command produces only the cartridge.

The [Ricochet clock regression](../tests/hub.c) passed in `make test` and `ASAN_OPTIONS=detect_leaks=0 make sanitize`. It drives `session_frame` with four scripted one-second windows (50, 30, 29 and 50 callbacks). The rounded average is 40, LOW stays at 29 after recovery and MAX MS preserves a 104 ms gap despite the 80 ms simulation cap. `make smoke` passed separately. These checks validate accounting only. The [hardware checklist](../device/README.md#hardware-test) explains the on-screen readings.

- `make test` rebuilds and compares the sample feed, rejects tampering, runs Ricochet through loss and retry, checks both earlier external games, 100 built-in switches, benchmark parity and release rules.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` runs the host suite including the signed parser. LeakSanitizer cannot inspect processes in this restricted workspace. CI uses default settings.
- `make -j2 package` builds with SDK 3.1.2 and runs the packaged Linux module and a mock HTTP integration test covering 24 connections, three installs, corruption, permission, timeout, cancellation and storage failures. Host mocks cannot establish actual device behavior.
- `make docker-test` requires Docker Compose v2 and a free port 8080. Release CI runs it during packaging. The development workspace has no Docker daemon. See [NETWORK](NETWORK.md) for reproduction.
- `./build/test-hub --frames` captures the library and games. `make download-test` captures source, address and list screens.
