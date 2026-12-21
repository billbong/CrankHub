# Handoff

**Last public build** · [CrankHub 0.17.0, build 19](https://github.com/billbong/CrankHub/releases/tag/v0.17.0). The [development catalog](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet and Sungrid. Development builds need no signing key.

**Current tree** · Repository cleanup only. The public ZIP and catalog are unchanged. Start with `make help`. The [Linux setup](DEVELOPMENT.md#setup) and [test map](DEVELOPMENT.md#checks) cover the reorganized tree.

## Next task

Implement the [approved sprite and collision prototype](ROADMAP.md#next). Start in [the renderer](../src/ink.c) and [Lua bindings](../src/cart.c). Use a small local game and a deterministic input replay to check the same behavior in the Hub and standalone host. Library grouping comes later.

**Blockers** · None for this prototype. No new decision from Bill is needed to begin. Physical Playdate results for build 19 are still open and optional.

**Verified on Linux** · SDK 3.1.2 passed `make test sanitize`, `make -j2 package` (includes smoke), `make check-library`, `make qa-showcases` and `make docker-test`. See [game checks](GAME_DEVELOPMENT.md#replay) for focused replays.
