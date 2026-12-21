# CrankHub

[Our vision](docs/VISION.md) is one Playdate installation, an independent online catalog and original games that keep working offline. A native C engine runs game rules written in Lua. Compatible new games should arrive over HTTPS without another sideload. Target 50 FPS whenever possible, with a minimum of 30 FPS in active play.

**CrankHub 0.17.0 · build 19** adds **Sungrid**. This development build downloads games from a fixed catalog. New catalog versions require a matching Hub update. Press **Up** for GitHub or your own Docker server. Turn the crank or press Left or Right, then press **A** to play. **B** returns to your cabinet. In the library, B opens options and the benchmarks.

**Remove one version** · Select an external game in the library and press **Down**. Check its title, ID and revision. **Keep** is selected by default. Press **B** to cancel, or **Right** then **A** to remove only that cartridge. Saves and recovery copies stay on the device. Keep your own copy of any USB or delisted game you may want again. Built-in games stay installed.

**Updates** · Open Downloads with **Up**. Each listing shows a revision and GET, UPDATE, INSTALLED or OLDER. An update uses another slot and keeps the earlier version. Select it with **A** to download. Older versions cannot use a newer save. If the connection drops during a game download, press **A** to [retry from the start](docs/NETWORK.md#interrupted-downloads) or **B** to return to the library.

**Download space** · Press **B** in the library for a compact storage and slot count in Options. The six external game slots share a 32 MiB limit covering cartridges, assets and temporary downloads. Saves and backups are separate. If a download would exceed the limit, the Hub stops and leaves your games in place. See [storage messages](docs/NETWORK.md#download-space).

**Personal bests** · Dock the crank during a verified game to see **BEST**. CrankHub saves improved scores at round end or on a clean exit. Launch a newer revision of the same verified game to carry the record forward. If the transfer or a checkpoint fails, **SAVE UNAVAILABLE** appears and the old record stays intact. The Hub retries failed checkpoints on resume, unlock or clean exit. Reopen the game to retry a failed transfer. Scores earned while storage is unavailable may be lost.

This applies to official catalog games installed with retained catalog evidence since 0.9.0. Older installations without evidence, USB-only games and custom publishers remain playable without protected scores. Standalone PDX games keep their own data.

**Automatic save recovery** · If a supported save repeatedly fails its checksum for the exact verified game revision, the Hub keeps the original bytes in a numbered `.bak` file under `Data/com.bruu.crankhub/Saves/`. **BACKUP KEPT   NEW SAVE** means you start with zero points and no unlocks. Recovery needs no confirmation. The backup preserves the damaged data for later inspection. It cannot reconstruct lost progress. Unknown formats, uncertain reads and mismatched builds leave the active file untouched. If storage is full, free space and reopen the game. Keep the Saves folder intact.

**Progress unlocks** · Games can now remember one highest unlocked stage alongside the personal best. The game chooses what the stage means and how to resume. CrankHub carries both values forward in one file. Existing 0.9.0 scores load with no stage unlocked. Keep using 0.10.0 or later once a stage is saved. The [Relay example](docs/GAME_BUILDS.md#relay) demonstrates this feature in local tests. Relay remains a local example.

- [Blacktide](games/blacktide/README.md) is a survival shooter with automatic fire and crank aiming.
- [Moonshift](games/moonshift/README.md) is an orbital catching game written in Lua.

Download [Sungrid](games/sungrid/README.md), [Ricochet](games/ricochet/main.lua) and [Skywire](games/skywire/main.lua) from the [development catalog](https://github.com/billbong/CrankHub/tree/catalog/feed). In Sungrid, use the crank or D-pad to select a lamp. A flips it and its direct neighbors. Light all nine cells on each of five grids. Installed games stay playable offline. See [the Docker guide](docs/NETWORK.md) for a private LAN mirror.

[Download CrankHub-0.17.0.zip](https://github.com/billbong/CrankHub/releases/download/v0.17.0/CrankHub-0.17.0.zip) · Upload the ZIP directly on [Playdate Sideload](https://play.date/account/sideload/). CrankHub installs alongside the earlier CrankBench app. See the [hardware test](device/README.md#hardware-test).

## Start here

- [Arcade and controls](docs/HUB.md)
- [Build your first Lua cartridge](docs/CARTRIDGES.md#first-lua-cartridge)
- [Cartridges and optional USB installation](docs/CARTRIDGES.md)
- [Local cartridge and standalone builds for Skywire and Ricochet](docs/GAME_BUILDS.md)
- [Publishing a device build](docs/RELEASING.md)
- [Current state and next task](docs/STATUS.md)
- [Roadmap and acceptance criteria](docs/ROADMAP.md)
- [Architecture and decisions](docs/ARCHITECTURE.md)
- [Benchmark protocol and results](docs/BENCHMARK.md)
- [Playdate build and measurement](device/README.md)
- [Instructions for contributors and agents](AGENTS.md)

## Quick start on Linux

Install a C11 compiler, Make, Python 3, OpenSSL 3 and Lua 5.4 development files. On Debian or Ubuntu use `build-essential python3 openssl pkg-config liblua5.4-dev`.

```sh
make test
make bench
make arena
```

The host suite runs offline. It needs no Playdate SDK. Use host results to check correctness and study bottlenecks. Check actual gameplay cadence and resource use on a physical Playdate.
