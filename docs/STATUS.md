# Handoff

**Hub** · [CrankHub 0.20.1, build 23](https://github.com/billbong/CrankHub/releases/tag/v0.20.1). The [development catalog](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet and Sungrid. Keep Relay and Undertow local.

**Reinstall fix** · The 0.20.0 Linux module showed the disk space hint when a simulated device refused to rename over a retained Sungrid receipt. The exact device error is unknown. [Installation](ARCHITECTURE.md#downloads-and-installation) now reuses a verified match, budgets only necessary staging bytes and distinguishes write, verification, rename and quota errors. Saves, backups and the 20-game limit are unchanged.

**Verified on Linux** · SDK 3.1.2 passed `make test sanitize`, `make -j2 GITHUB_ACTIONS=true package` and `make check-library`. The [menu replay](../tests/catalog/reinstall.py) removed all downloads, installed Skywire then Sungrid in one session and recovered BEST 500 offline. The GitHub files passed through mock HTTP. Tests cover retained and missing receipts, different builds, interrupted installs and the exact 32 MiB boundary. Physical Playdate confirmation, timing and power loss remain open.

## Next task

Test [runtime compatibility](ROADMAP.md#next) with a game requiring the [provisional sprite API](GAME_DEVELOPMENT.md#sprites-and-contacts). Keep incompatible games out of older clients' listings and verify upgrades preserve the last playable build and record. No format freeze.
