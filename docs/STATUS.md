# Handoff · 2026-12-18

Read [VISION](VISION.md) and [AGENTS.md](../AGENTS.md) first. Ask one to three high-level steering questions per CrankHub prompt, including test submissions. Avoid repeating settled questions.

## Active work

CrankHub 0.7.0 build 8 introduces [GitHub HTTPS snapshots and a private Docker LAN mirror](NETWORK.md). The owner approved both. Existing trusted [USB games](CARTRIDGES.md) still work. Ricochet is a separate download for devices with Moonrush and Skywire already installed. No automatic background requests. No persistent server provisioned. The public snapshot uses a one-time demo key. A private publisher can add games without another app build. Keep Bill B., com.bruu.crankhub and the [release policy](RELEASING.md).

**Hardware request** · The owner confirmed USB and [Skywire results](BENCHMARK.md#skywire-on-hardware--usb-cartridge). Now follow the [Wi-Fi playtest](../device/README.md#hardware-test). Verify permission prompts, TLS, download, offline relaunch and previous games. Record errors, callback timing and cancellation. Only the separate benchmark reports Lua allocation peaks. No physical Wi-Fi evidence yet.

**Storage inventory (build 8)** · [Cartridges](../src/cart.c) have no save/load API. [Device file access](../device/main.c) reads installed games and writes a benchmark CSV. [Downloads](../device/download.c) stage and rename packages. The [parser](../src/package.c) checks ID and revision against the filename, but installed packages carry no authenticated publisher identity. The owner confirmed that uninstalling a cartridge keeps its save. Deletion requires a separate explicit action. [Save identity across revisions and publishers](ARCHITECTURE.md#open-question-for-cartridge-saves) remains open.

**Next independent task** · Test custom publisher acceptance and recovery on device. Plan safe in-app removal and per-game saves. Continue the [dual build](GAME_BUILDS.md) with one Skywire cartridge and direct-launch PDX, then compare identical replays. The format is provisional. Get owner agreement on production publisher custody and central hosting before deployment. Keep Pip local. The owner deferred microphone, streaming, the Codex companion and Mini3D integration. Prioritize the engine over Blacktide expansion.

## Cloud verification on the 0.7.0 baseline

From `7304261`, run `export PLAYDATE_SDK_LICENSE_ACCEPTED=yes` after license acceptance and `source scripts/setup-linux.sh`. Host tests and sanitizers below passed before and after the [custom publisher test](../tests/custom_feed.py). Each `make download-test` signs the sample catalog with a temporary key. The mock rejects this catalog on GitHub, cancels LAN verification, then reopens and installs Ricochet after confirmation (24 connections, three installs total). Check the displayed fingerprint on hardware. See the [prioritized backlog](BACKLOG.md).

The [workspace ARM setup](../device/README.md#workspace-only-arm-tools-on-debian-13-amd64) resolved the missing compiler. On test branch commit `9173ed0` (unchanged device sources from `v0.7.0`, build 8), `make -j2 package` passed twice with SDK 3.1.2 and GCC 14.2.1, including a fresh source tree. Both builds produced identical 124,359-byte ARM `pdex.bin` files. The Linux module passed twice per build with mock callbacks and rejected the short report. `python3 scripts/release.py check` and `unzip -t build/CrankHub-0.7.0.zip` passed. No release was published. Docker, sideloading and physical Wi-Fi remain untested in this run.

## Verification

The [Ricochet clock regression](../tests/hub.c) passed in `make test` and `ASAN_OPTIONS=detect_leaks=0 make sanitize`. It drives `session_frame` with four scripted one-second windows (50, 30, 29 and 50 callbacks). The rounded average is 40, LOW stays at 29 after recovery and MAX MS preserves a 104 ms gap despite the 80 ms simulation cap. `make smoke` passed separately. These checks validate accounting only. Compare the next physical Ricochet result with the [hardware checklist](../device/README.md#hardware-test).

- `make test` rebuilds and compares the sample feed, rejects tampering, runs Ricochet through loss and retry, checks both earlier external games, 100 built-in switches, benchmark parity and release rules.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` runs the host suite including the signed parser. LeakSanitizer cannot inspect processes in this restricted workspace. CI uses default settings.
- `make -j2 package` builds with SDK 3.1.2 and runs the packaged Linux module and a mock HTTP integration test covering 24 connections, three installs, corruption, permission, timeout, cancellation and storage failures. Host mocks cannot establish actual device behavior.
- `make docker-test` requires Docker Compose v2 and a free port 8080. Release CI runs it during packaging. The development workspace has no Docker daemon. See [NETWORK](NETWORK.md) for reproduction.
- `./build/test-hub --frames` captures the library and games. `make download-test` captures source, address and list screens.
