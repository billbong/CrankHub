# Handoff

**Last public build** · [CrankHub 0.18.0, build 20](https://github.com/billbong/CrankHub/releases/tag/v0.18.0). The [development catalog](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet and Sungrid. Development builds need no signing key.

**Catalog** · [Publish a game](DEVELOPMENT.md#catalog) independently of the Hub. GitHub refreshes on request. Older clients and the LAN mirror retain their snapshots. No new hardware evidence.

## Next task

Build the [sprite and collision prototype](ROADMAP.md#next) around a small crank-controlled game. Show a near miss and a hit against an animated obstacle. Replay the same inputs in the Hub and standalone host and compare frames and collision outcomes. Start in [the renderer](../src/ink.c) and [Lua bindings](../src/cart.c). Review [cartridge limits](GAME_DEVELOPMENT.md#cartridge-format-1) as sprite assets take shape. Library grouping comes later.

**Blockers** · None for this prototype. No new decision from Bill is needed to begin. Physical Playdate results for build 20 are still open and optional.

**Verified on Linux** · SDK 3.1.2 passed `make test sanitize`, `make -j2 package` (includes smoke), `make check-library`, `make publish-game` against a disposable remote and `make docker-test`. See [game checks](GAME_DEVELOPMENT.md#replay) for focused replays.
