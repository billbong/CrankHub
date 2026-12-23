# Development

All commands run from the repository root. Start with `make help`. For game code use the [author guide](GAME_DEVELOPMENT.md).

## Setup

**Host only** · Use GNU Make, a C11 compiler, Python 3.10+, pkg-config and Lua 5.4 development files. On Debian install `git build-essential python3 pkg-config liblua5.4-dev`. Run `make test`. No SDK, key or network connection is needed for this suite.

**Playdate on Linux x86-64** · Add curl, CA certificates, tar, gzip, GNU coreutils, ARM GCC and newlib. Debian packages include `gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-dev libnewlib-arm-none-eabi`. Use paths without spaces. After accepting the [Panic SDK license](https://play.date/dev/sdk-license/), run in Bash

```sh
export PLAYDATE_SDK_LICENSE_ACCEPTED=yes
source scripts/setup-linux.sh
make test sanitize
make -j2 package
```

[Setup](../scripts/setup-linux.sh) verifies new downloads, builds Lua 5.4.8 and exports paths for this shell. It reuses Playdate SDK 3.1.2 and Lua from `../crankhub-deps` or `CRANKHUB_DEPS`. Source it in each new shell. In the existing Cloud workspace, if ARM GCC is absent from PATH and a local toolchain exists, first run `export PATH="$PWD/../crankhub-arm/root/usr/bin:$PATH"`.

After switching toolchains or flags, use a fresh checkout or clean generated outputs with `make clean` and `make -C device clean`. The first removes the entire root build directory, including local previews.

## Checks

| Change | Command | Coverage |
| --- | --- | --- |
| Documentation | `make check-docs` | Internal links, anchors and agent entry points |
| Shared C or Lua | `make test sanitize` | Host games, replay parity, package integrity and [mixed input](../tests/games/mixed.py) for all ten games under ASan and UBSan |
| Device or SDK glue | `make smoke` | ARM build, Linux SDK module, download checks and exclusion of diagnostics |
| Catalog, storage or saves | `make check-library` | Runtime selection, Lockmere, Relay, Lantern, Raydash, Undertow, 20-game navigation, updates, deletion, offline reopening, Sungrid, record migration, interrupted writes and retry |
| Game behavior | [Targeted replays](GAME_DEVELOPMENT.md#replay) | Input, frames, score and audio across hosts |
| Distribution | `make package`, `make game-zips` | Hub ZIP and separate showcase test ZIPs |
| LAN server | `make docker-test` | Loopback mirror on a free port, file equality, denied source access and teardown |
| Measurement | [Benchmark skill](../.agents/skills/crankhub-benchmark/SKILL.md) | Replays, hardware CSV, timing and memory |

Use `make check-capacity`, `make check-offline`, `make check-sungrid`, `make check-saves`, `make check-save-pd` or `make check-save-update` to isolate a library failure. The first three use the packaged Linux Hub. SDK callbacks simulate network and storage faults. A fresh process checks offline startup. Physical power loss and device speed require separate observations.

After building the Hub and module runner, run `python3 tests/catalog/stack.py` to isolate the 0.23.0 crash paths. Optional arguments are the Linux module path and feed directory. The test uses a guarded 16 KiB stack for each SDK update. This is a regression budget. Hardware stack availability varies with the calling context. ARM builds reject individual frames over 4 KiB in the Hub entry point, downloads, receipt, save and feed code. Inspect GCC `.su` reports under `device/build` for per-function usage.

The [root Makefile](../Makefile) owns builds. [Host tests](../tests/host.mk), [SDK tests](../tests/sdk/targets.mk) and [CrankBench diagnostics](../crankbench/tests/targets.mk) own their targets. Build the separate developer app with `make -C crankbench check smoke`. Only the Hub ships in the player ZIP. The SDK runner includes private fixtures for the mock, showcase games, local projects and offline sessions. Keep replay state isolated per process.

## Catalog

The Hub fetches [runtime.txt](https://raw.githubusercontent.com/billbong/CrankHub/catalog/feed/runtime.txt) once each time the player confirms GitHub as the source. The [catalog branch](https://github.com/billbong/CrankHub/tree/catalog/feed) is authoritative. GitHub caches can delay visibility. Keep write access restricted to trusted publishers. See [installation and save safety](ARCHITECTURE.md#downloads-and-installation).

Publish each finished, sufficiently tested player-facing game by default. Keep technical fixtures and prototypes local. Respect any explicit publication holds.

1. Review and test a self-contained [game](GAME_DEVELOPMENT.md). Use a new ID or increase its revision. Check the target Hub supports its Lua API.
2. Run `make publish-game GAME=sungrid` with Git push access to the intended origin. This publishes immediately. The [command](../scripts/publish_game.py) checks startup, reads the latest branch and pushes the listing and payload together. An upgrade removes the previous payload for that ID in the same commit. Git history retains it. Other games stay intact. Identical runs do nothing. A conflicting push requires a retry. The catalog holds up to 20 games.
3. Reopen Downloads → GitHub, install, launch, quit and restart offline. Commit the game source separately. No Hub rebuild, manual checksum, key or change to PROJECTS is needed.

To replay single and batch installs against two eight-game snapshots, run `PYTHONPATH=scripts python3 tests/catalog/upgrade_all.py OLD_FEED NEW_FEED` with all eight revisions increasing.

For a coordinated catalog update, run `python3 scripts/publish_game.py skywire ricochet` after building the host runner and testing both games. All listed projects pass startup checks before staging. For the 0.24 to 0.25 transition, run `PYTHONPATH=scripts python3 tests/catalog/upgrade_all.py OLD_FEED NEW_FEED` with the previous and candidate catalog directories. This installs eight games, updates each through Downloads and launches them again without a network. A single push updates the catalog. Run `make sanitize` for the [extended playthroughs](../tests/games/endurance.h).

The main branch feed and PROJECTS are frozen revision-one replay and LAN fixtures. The fixture builder decodes those bytes directly. Use `make check-game GAME=skywire` to build the current source. The publisher keeps the newest package per ID at the catalog tip. When requirements rise it records a [pointer to the previous commit](ARCHITECTURE.md#downloads-and-installation) for clients from 0.21 onward. Use `make check-capacity` to exercise a disposable Git history, a blocked game, a compatible upgrade and a damaged record. To replay live downloads, copy the catalog feed to a temporary directory. Run `PYTHONPATH=scripts python3 tests/catalog/lantern.py /path/to/feed` and repeat with `lockmere.py`, `relay.py`, `raydash.py` and `undertow.py`.

Earlier Hubs only know fixed filenames. The publisher generates `library.txt` for 0.20 (levels 1 and 2) and a shared six-game `live.txt` for 0.18 and 0.19 (level 1). These clients cannot display a sideload prompt or follow history. If a level has no compatible games, its generated listing is omitted until a game qualifies again. Keep the frozen `index.txt` and `dev-1.txt` unchanged. Older pinned downloads can become unavailable when superseded. Retain installation receipts on device.

**Private mirror** · Use the matching release checkout with Docker Compose v2. Set `CRANK_BIND` to the host’s LAN IPv4 address, then run `docker compose up -d --build --wait`. Without it, Compose binds all IPv4 interfaces. Use a trusted network and keep port 8080 private. In Downloads choose Docker, select an octet with Left or Right and adjust it with the crank or Up and Down. A connects. Stop with `docker compose down`. A mismatched snapshot is refused.

## Publication

Push verified changes to main. Publish every finished runnable Hub milestone. Documentation and behavior-preserving maintenance need no release. Hardware tests are optional. Fix known blockers and failed automated checks before shipping.

**Hub** · Keep author Bill B. and bundle ID `com.bruu.crankhub`. Run `python3 scripts/release.py patch` once per distribution, or use `minor` or `major` as appropriate. Advance SemVer and increment buildNumber by exactly one. Refresh links and release notes. Test the user path, build `build/CrankHub-VERSION.zip` and inspect its contents. The packager verifies a temporary ZIP before replacing the previous output. It checks the compressed ARM image against the pinned SDK header, including the relocation table length. Commit [pdxinfo](../device/Source/pdxinfo) with the release. Run `python3 scripts/release.py check` with full Git history after committing.

A main push changing pdxinfo triggers the [release workflow](../.github/workflows/release.yml). It builds, tests, publishes the version tag and verifies the upload. Check the run and existing tags before retrying. Never overwrite a release. Download the public ZIP, verify it with [release.verify](../scripts/release.py) and link it directly. Only the device ZIP is attached. Playdate account upload belongs to the player.

**Standalone games** · Keep independent SemVer, build numbers and `com.bruu.<game>` identities. Update [candidate metadata](../scripts/game_candidate.py) for the next distribution. From a clean checkout run `make game-candidate GAME=skywire` or use `ricochet`. Verify the ARM package, metadata, license and embedded cartridge. Publish versioned ZIPs and checksums in [pdx-releases](../pdx-releases/), without game tags or GitHub Releases. Verify the downloads. Never publish local test identities.

Keep SDKs, secrets, generated files and machine paths out of Git. The reviewed public catalog, compiled digest source and published standalone ZIPs are exceptions for distribution. Preserve the [Lua license](../device/Source/LUA-LICENSE.txt) and [Monocypher license](../third_party/monocypher/LICENCE.md).

## Optional device check

Follow the [player instructions](../README.md#start-playing). Install a new game, earn a record, quit and reopen after a power cycle with Wi-Fi off. Check the record while docked. Note build, device revision, OS, source, first error and any result screen. Keep personal addresses and photos private.
