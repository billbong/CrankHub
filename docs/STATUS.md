# Handoff · 2026-12-18

Read [VISION](VISION.md) and [AGENTS.md](../AGENTS.md) first. Ask one to three high-level steering questions per CrankHub prompt, including test submissions. Avoid repeating settled questions.

## Active work

CrankHub 0.7.0 build 8 introduces [GitHub HTTPS snapshots and a private Docker LAN mirror](NETWORK.md). The owner approved both. Existing trusted [USB games](CARTRIDGES.md) still work. Ricochet is a separate download for devices with Moonrush and Skywire already installed. No automatic background requests. No persistent server provisioned. The public snapshot uses a one-time demo key. A private publisher can add games without another app build. Keep Bill B., com.bruu.crankhub and the [release policy](RELEASING.md).

**Hardware request** · The owner confirmed USB and [Skywire results](BENCHMARK.md#skywire-on-hardware--usb-cartridge). Now follow the [Wi-Fi playtest](../device/README.md#hardware-test). Verify permission prompts, TLS, download, offline relaunch and previous games. Record errors, peak RAM, frame timing and cancellation on hardware. No physical Wi-Fi evidence yet.

**Next independent task** · Test custom publisher acceptance and recovery on device. Plan safe in-app removal and per-game saves. Continue the [dual build](GAME_BUILDS.md) with one Skywire cartridge and direct-launch PDX, then compare identical replays. The format is provisional. Get owner agreement on production publisher custody and central hosting before deployment. Keep Pip local. The owner deferred microphone, streaming, the Codex companion and Mini3D integration. Prioritize the engine over Blacktide expansion.

## Verification

- `make test` rebuilds and compares the sample feed, rejects tampering, runs Ricochet through loss and retry, checks both earlier external games, 100 built-in switches, benchmark parity and release rules.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` runs the host suite including the signed parser. LeakSanitizer cannot inspect processes in this restricted workspace. CI uses default settings.
- `make -j2 package` builds with SDK 3.1.2 and runs the packaged Linux module and a mock HTTP integration test covering 20 connections, two installs, corruption, permission, timeout, cancellation and storage failures. Host mocks cannot establish actual device behavior.
- `make docker-test` requires Docker Compose v2 and a free port 8080. Release CI runs it during packaging. The development workspace has no Docker daemon. See [NETWORK](NETWORK.md) for reproduction.
- `./build/test-hub --frames` captures the library and games. `make download-test` captures source, address and list screens.
