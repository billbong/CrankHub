# Handoff · 2026-12-18

Read [VISION](VISION.md) and [AGENTS.md](../AGENTS.md) first. Ask one to three high-level steering questions per CrankHub prompt, including test submissions. Avoid repeating settled questions.

## Active work

CrankHub 0.8.0 build 9 fetches the signed [catalog branch](NETWORK.md) on demand. The old 0.7.0 tag is unchanged. The new public test key is pinned. Anonymous raw downloads matched all four files. The same host parser and download tests passed against the live bytes and a locally reordered, re-signed index without rebuilding.

**Owner decision · catalog signing key backup pending.** At the next release, guide Bill through generating a separate encryption key pair on his computer. Only the public encryption key is shared. Bill keeps the private decryption key on his computer. Verify the recipient fingerprint with Bill and confirm the existing signing key matches the public key pinned in 0.8.0 build 9. If unavailable or mismatched, stop and discuss recovery before signing. Otherwise encrypt the signing key for Bill and deliver the encrypted backup privately, outside Git and release assets. Confirm local recovery before marking it complete. No new app connection or signing key rotation is planned. Workspace persistence is not guaranteed.

**Hardware feedback** · The owner confirmed a GitHub Wi-Fi installation and recalls a minimum around 49 FPS. Build, game, setup and exact value were unconfirmed. This predates 0.8.0. Check the new branch lookup and offline relaunch on hardware.

**Storage inventory (build 8)** · [Cartridges](../src/cart.c) have no save/load API. [Device file access](../device/main.c) reads installed games and writes a benchmark CSV. [Downloads](../device/download.c) stage and rename packages. The [parser](../src/package.c) checks ID and revision against the filename, but installed packages carry no authenticated publisher identity. The owner confirmed that uninstalling a cartridge keeps its save. Deletion requires a separate explicit action. [Save identity across revisions and publishers](ARCHITECTURE.md#open-question-for-cartridge-saves) remains open.

**Next independent task** · Test custom publisher acceptance and recovery on device. Plan safe in-app removal and per-game saves. For the [dual build](GAME_BUILDS.md), compare Ricochet paddle movement in the hub and direct host. The format is provisional. Get owner agreement on production publisher custody and central hosting before deployment. Keep Pip local. The owner deferred microphone, streaming, the Codex companion and Mini3D integration. Prioritize the engine over Blacktide expansion.

## Integration on the 0.8.0 baseline

Combined main at `ef57417`, the backup decision at `fb5041c` and the test branch through `d64adcc`. With Lua 5.4.8 host flags, SDK 3.1.2 and workspace ARM GCC, `make test`, `ASAN_OPTIONS=detect_leaks=0 make sanitize` and `make qa-showcases` passed. The latter covered three cartridge startups, 24 mock HTTP connections, three installs, two packaged Linux hub runs and the Skywire-only ARM build and Linux replay (601 frames, seven synth calls). No graphical simulator or hardware run. No changes to published artifacts.

## Cloud verification on the 0.7.0 baseline

From `7304261`, run `export PLAYDATE_SDK_LICENSE_ACCEPTED=yes` after license acceptance and `source scripts/setup-linux.sh`. Host tests and sanitizers below passed before and after the [custom publisher test](../tests/custom_feed.py). Each `make download-test` signs the sample catalog with a temporary key. The mock rejects this catalog on GitHub, cancels LAN verification, then reopens and installs Ricochet after confirmation (24 connections, three installs total). Check the displayed fingerprint on hardware. See the [prioritized backlog](BACKLOG.md).

The [workspace ARM setup](../device/README.md#workspace-only-arm-tools-on-debian-13-amd64) resolved the missing compiler. On test branch commit `9173ed0` (unchanged device sources from `v0.7.0`, build 8), `make -j2 package` passed twice with SDK 3.1.2 and GCC 14.2.1, including a fresh source tree. Both builds produced identical 124,359-byte ARM `pdex.bin` files. The Linux module passed twice per build with mock callbacks and rejected the short report. `python3 scripts/release.py check` and `unzip -t build/CrankHub-0.7.0.zip` passed. No release was published. Docker, sideloading and physical Wi-Fi remain untested in this run.

## Verification

On the Skywire state branch, `make qa-showcases` passed both packaged and instrumented Linux replays (601 images, seven notes, 3,119 matching snapshots of 14 Lua fields). The [replay](GAME_BUILDS.md#experimental-skywire-replay) verified shield activation, countdown, loss at tick 787, frozen results and a full 18-gate win after retry (2,710 points, three hull points, ALL CLEAR at tick 1916). `make test` and `ASAN_OPTIONS=detect_leaks=0 make sanitize` passed separately. The probe runs only in temporary Linux modules. ARM was built but not run on hardware.

Run `make qa-showcases` locally after [Linux setup](../device/README.md#linux-x86-64-build) with host Lua 5.4, the Playdate SDK and ARM GCC with newlib. It checks all three cartridge startups, hub smoke tests and two temporary direct PDX builds. After Skywire landed on main at `0d70cb1`, the shared builder passed [Ricochet startup](GAME_BUILDS.md#experimental-ricochet-startup) through the first brick (100 points) and the full Skywire replay. Both ARM builds passed packaging checks. Only Linux modules ran. The first failing step stops the run.

A private Skywire experiment on `350af8f` embedded the checked 3,359-byte package in a separate SDK 3.1.2 PDX. The same bytes were found in the ARM ELF and Linux module. Two runs matched all 601 framebuffers between the packaged hub and direct Linux modules using mock SDK callbacks (seed 1000, initial angle 90, then 600 steps at 20 ms, angle `3*i % 360`, A when `i % 130 == 9`, starting at i=1). The original proof compared rendered output only. The current test also compares synth calls. Before adding audio, it caught the missing 110 Hz boost at frame 9. With the direct synth enabled, all 601 framebuffers and seven gameplay notes matched. That initial experiment did not check audible output, device timing or internal state. The direct host now handles pause and control help locally. The current replay accounts for the different footer and verifies retry after loss, including shield input. The hub keeps its original B behavior. The [opt-in reproduction](GAME_BUILDS.md#experimental-skywire-replay) now runs with `python3 tests/skywire/check.py`. Its temporary PDX has a test-only ID and is discarded after use.

[Checked cartridge builds](CARTRIDGES.md#check-startup-before-replacing-a-package) now run via `make check-game GAME=skywire`. Skywire, Moonrush and Ricochet passed on the host. `make test` covers retaining a working package after initialization, first draw or update failure. This command produces only the cartridge.

The [Ricochet clock regression](../tests/hub.c) passed in `make test` and `ASAN_OPTIONS=detect_leaks=0 make sanitize`. It drives `session_frame` with four scripted one-second windows (50, 30, 29 and 50 callbacks). The rounded average is 40, LOW stays at 29 after recovery and MAX MS preserves a 104 ms gap despite the 80 ms simulation cap. `make smoke` passed separately. These checks validate accounting only. The [hardware checklist](../device/README.md#hardware-test) explains the on-screen readings.

- `make test` rebuilds and compares the sample feed, rejects tampering, runs Ricochet through loss and retry, checks both earlier external games, 100 built-in switches, benchmark parity and release rules.
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` runs the host suite including the signed parser. LeakSanitizer cannot inspect processes in this restricted workspace. CI uses default settings.
- `make -j2 package` builds with SDK 3.1.2 and runs the packaged Linux module and a mock HTTP integration test covering 24 connections, three installs, corruption, permission, timeout, cancellation and storage failures. Host mocks cannot establish actual device behavior.
- `make docker-test` requires Docker Compose v2 and a free port 8080. Release CI runs it during packaging. The development workspace has no Docker daemon. See [NETWORK](NETWORK.md) for reproduction.
- `./build/test-hub --frames` captures the library and games. `make download-test` captures source, address and list screens.
