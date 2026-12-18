# CrankHub

A native C hub for Playdate games. The goal is to install one PDX over USB, then browse, download and play original cartridges offline. Games target the hub's API. Compatibility with arbitrary PDX files is out of scope.

**Phase 1 is an experiment.** Compare native C, embedded Lua 5.4 and a small bytecode interpreter on the same deterministic workload before committing to a scripting language.

**Current test build · CrankBench 0.3.0** runs six motion controls and three pursuit cases automatically. Follow the [hardware test](device/README.md#hardware-test) and return the CSV or a photo of the Pursuit table. The test contains no network client.

[GitHub Releases](https://github.com/billbong/CrankHub/releases) · Upload the named CrankBench ZIP directly on [Playdate Sideload](https://play.date/account/sideload/). GitHub's automatic source archives contain the repository.

## Start here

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

The host suite runs offline. It needs no Playdate SDK. Use host results to check correctness and study bottlenecks. Only measurements on a physical Playdate can settle the runtime choice.
