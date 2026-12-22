# Handoff

**Hub** · [CrankHub 0.20.0, build 22](https://github.com/billbong/CrankHub/releases/tag/v0.20.0). The [development catalog](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet and Sungrid. Keep Relay and Undertow local. See [publication](DEVELOPMENT.md#catalog) before shipping a game.

**Library decision** · One cabinet per ID, newest valid revision only. Twenty external games share 32 MiB. Down shows size and removal scope. Options shows totals. Updates replace older copies after verification. Removal preserves progress. See [storage and installation](ARCHITECTURE.md#downloads-and-installation).

**Verified on Linux** · SDK 3.1.2 passed `make test sanitize`, `make -j2 package` with CI checks and `make check-library`. [Twenty generated games](../tests/catalog/library.py) exercised four catalog pages, a full library, interruption between renames, offline recovery, revision 2 to 10, removal and reinstall. The live GitHub files passed the Sungrid replay through mock SDK networking. ARM GCC 14.2.1 allocated 2,664 static bytes for Arcade, 3,328 for the file snapshot and 80 for the newest-file map, independent of occupancy. Device timing, runtime memory and physical power loss remain unmeasured.

## Next task

Test [runtime compatibility](ROADMAP.md#next) with a game requiring the [provisional sprite API](GAME_DEVELOPMENT.md#sprites-and-contacts). Keep incompatible games out of older clients' listings and verify upgrades preserve the last playable build and record. No format freeze.
