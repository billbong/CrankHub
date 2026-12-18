# Handoff · 2026-12-18

Read [VISION](VISION.md) and [AGENTS.md](../AGENTS.md) first. Ask one to three high-level steering questions per CrankHub prompt, including test submissions. Avoid repeating settled questions.

## Active work

CrankHub 0.8.0 build 9 fetches the signed [catalog branch](NETWORK.md) on demand. The old 0.7.0 tag is unchanged. The new public test key is pinned. Anonymous raw downloads matched all four files. The same host parser and download tests passed against the live bytes and a locally reordered, re-signed index without rebuilding.

**Owner decision · catalog signing key backup pending.** At the next release, guide Bill through generating a separate encryption key pair on his computer. Only the public encryption key is shared. Bill keeps the private decryption key on his computer. Verify the recipient fingerprint with Bill and confirm the existing signing key matches the public key pinned in 0.8.0 build 9. If unavailable or mismatched, stop and discuss recovery before signing. Otherwise encrypt the signing key for Bill and deliver the encrypted backup privately, outside Git and release assets. Confirm local recovery before marking it complete. No new app connection or signing key rotation is planned. Workspace persistence is not guaranteed.

**Hardware feedback** · The owner confirmed a GitHub Wi-Fi installation and recalls a minimum around 49 FPS. Build, game, setup and exact value were unconfirmed. This predates 0.8.0. Check the new branch lookup and offline relaunch on hardware.

**Next independent task** · Test custom publisher acceptance and recovery on device. Plan safe in-app removal and per-game saves. Continue the [dual build](GAME_BUILDS.md) with one Skywire cartridge and direct-launch PDX, then compare identical replays. The format is provisional. Get owner agreement on production publisher custody and central hosting before deployment. Keep Pip local. The owner deferred microphone, streaming, the Codex companion and Mini3D integration. Prioritize the engine over Blacktide expansion.

## Verification

- `make test` rebuilds and compares the sample feed, rejects tampering, runs Ricochet through loss and retry, checks both earlier external games, 100 built-in switches, benchmark parity and release rules.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` runs the host suite including the signed parser. LeakSanitizer cannot inspect processes in this restricted workspace. CI uses default settings.
- `make -j2 package` builds with SDK 3.1.2 and runs the packaged Linux module and a mock HTTP integration test covering 20 connections, two installs, corruption, permission, timeout, cancellation and storage failures. Host mocks cannot establish actual device behavior.
- `make docker-test` requires Docker Compose v2 and a free port 8080. Release CI runs it during packaging. The development workspace has no Docker daemon. See [NETWORK](NETWORK.md) for reproduction.
- `./build/test-hub --frames` captures the library and games. `make download-test` captures source, address and list screens.
