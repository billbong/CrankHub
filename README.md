# CrankHub

[Our vision](docs/VISION.md) is one Playdate installation, an independent online catalog and original games that keep working offline. A native C engine runs game rules written in Lua. Compatible new games should arrive over HTTPS without another sideload. Target 50 FPS whenever possible, with a minimum of 30 FPS in active play.

**CrankBench 0.4.0 · build 5** is the Phase 1 test app. Press **A** for [Blacktide](games/blacktide/README.md), a top-down shooter with crank aiming, automatic fire and a kraken. Press **B** on the title screen for the nine runtime benchmarks. Everything runs locally. The catalog and downloadable cartridge loader are still planned.

[Download CrankBench-0.4.0.zip](https://github.com/billbong/CrankHub/releases/download/v0.4.0/CrankBench-0.4.0.zip) · Upload this ZIP directly on [Playdate Sideload](https://play.date/account/sideload/). See the [hardware test](device/README.md#hardware-test) for what to try and photograph.

## Start here

- [Hub interface concept](docs/HUB.md)
- [Planned cartridge and standalone builds](docs/GAME_BUILDS.md)
- [Publishing a device build](docs/RELEASING.md)
- [Current state and next task](docs/STATUS.md)
- [Roadmap and acceptance criteria](docs/ROADMAP.md)
- [Architecture and decisions](docs/ARCHITECTURE.md)
- [Benchmark protocol and results](docs/BENCHMARK.md)
- [Playdate build and measurement](device/README.md)
- [Instructions for contributors and agents](AGENTS.md)

## Quick start on Linux

Install a C11 compiler, Make, Python 3 and Lua 5.4 development files. On Debian or Ubuntu use `build-essential python3 pkg-config liblua5.4-dev`.

```sh
make test
make bench
make arena
```

The host suite runs offline. It needs no Playdate SDK. Use host results to check correctness and study bottlenecks. Check actual gameplay cadence and resource use on a physical Playdate.
