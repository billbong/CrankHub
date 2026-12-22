# Handoff

**Hub** · [CrankHub 0.22.0, build 25](https://github.com/billbong/CrankHub/releases/tag/v0.22.0). [GitHub Downloads](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet, Sungrid, Undertow and Raydash. Keep Relay local.

**Decisions** · D-pad Up in the library opens Downloads. B → Manage Games handles read-only game and save details and confirmed removal. Preserve records and backups. Keep benchmarks in the separate [CrankBench](../crankbench/device/main.c) developer app. [Raydash](GAME_DEVELOPMENT.md#swept-contacts) introduces runtime 3 for continuous circle contacts.

**Verified on Linux** · SDK 3.1.2, host and sanitizer suites, CI package checks, Docker, `make check-library` and separate CrankBench replays. [Raydash](../tests/catalog/raydash.py) earned 3,200 points, survived removal and reinstall, then resumed map six offline. CrankBench recorded a 28,019-byte Lua peak on that route and zero live bytes after close. A 0.21 module dismissed the upgrade notice and installed Skywire. Device speed, physical writes and power loss remain unverified.

## Next task

Test [repeated save replacement](ROADMAP.md#next) under device filesystem constraints. Keep both game and record playable through failed writes.
