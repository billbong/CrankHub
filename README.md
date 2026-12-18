# CrankHub

[Our vision](docs/VISION.md) is one Playdate installation, an independent online catalog and original games that keep working offline. A native C engine runs game rules written in Lua. Compatible new games should arrive over HTTPS without another sideload. Target 50 FPS whenever possible, with a minimum of 30 FPS in active play.

**CrankHub 0.6.0 · build 7** adds trusted local USB games to a miniature arcade hosted by Pip. Turn the crank or press Left or Right, then press **A** to play. **B** returns to your cabinet. In the library, B opens options and the benchmarks. No network client or game saves yet.

- [Blacktide](games/blacktide/README.md) is a survival shooter with automatic fire and crank aiming.
- [Moonshift](games/moonshift/README.md) is an orbital catching game written in Lua.

Add [Moonrush](games/moonrush/main.lua) and [Skywire](games/skywire/main.lua) to that installation via USB. Follow the [hardware test](device/README.md#hardware-test) for direct links and installation steps. The packages are unsigned. Use trusted games only.

[Download CrankHub-0.6.0.zip](https://github.com/billbong/CrankHub/releases/download/v0.6.0/CrankHub-0.6.0.zip) · Upload the ZIP directly on [Playdate Sideload](https://play.date/account/sideload/). CrankHub installs alongside the earlier CrankBench app. See the [hardware test](device/README.md#hardware-test).

## Start here

- [Arcade and controls](docs/HUB.md)
- [USB packages and self-hosted catalog preparation](docs/CARTRIDGES.md)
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
