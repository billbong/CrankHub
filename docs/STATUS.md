# Handoff

**Hub** · [CrankHub 0.21.0, build 24](https://github.com/billbong/CrankHub/releases/tag/v0.21.0). [GitHub Downloads](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet, Sungrid and Undertow. Keep Relay local.

**Decisions** · Offer the highest [compatible revision](ARCHITECTURE.md#downloads-and-installation) with an optional sideload prompt. Keep one current payload per ID. Players choose installs and removals. Options shows free library space and slots. Protect a damaged older save with a verified backup before resetting. Keep error codes on screen and send no telemetry.

**Verified on Linux** · SDK 3.1.2, host tests and sanitizers, CI package checks, Docker and `make check-library`. [Compatibility replay](../tests/catalog/compatibility.py) covered a blocked game, history selection, upgrade, backup failure and retry. [Undertow](../tests/catalog/undertow.py) reached 1,800 points via the fourth GitHub row and resumed Abyss offline. Six host runs peaked at 23,767 Lua bytes and 46,936 draw units. Device timing, physical writes and power loss remain unverified.

## Next task

Test [repeated save replacement](ROADMAP.md#next) under device filesystem constraints. Keep both game and record playable through failed writes.
