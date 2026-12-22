# Handoff

**Hub** · [CrankHub 0.23.0, build 26](https://github.com/billbong/CrankHub/releases/tag/v0.23.0). [GitHub Downloads](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet, Sungrid, Undertow, Raydash, Lantern and [Relay](GAME_DEVELOPMENT.md#relay).

**Decisions** · Runtime 4 adds [scrolling maps](GAME_DEVELOPMENT.md#scrolling-maps) and [versioned game memory](GAME_DEVELOPMENT.md#game-memory). Lua defines the fields. The Hub checks identity, keeps a previous generation and backs up incompatible records. Options shows the save format. Up in the library opens Downloads. Keep measurements in CrankBench.

**Verified on Linux** · [Relay revision 3](../tests/catalog/relay.py) installed from row seven, scored 300 and resumed at BASE offline without losing the record. Both hosts accepted 353° and 7° and rejected 352° and 8°.

**Hub release checks** · SDK 3.1.2, host and sanitizer suites, library and package checks. [Lantern](../tests/catalog/lantern.py) resumed after removal and reinstall, restored a damaged checkpoint and completed a 1,000-point run offline. The [20-game replay](../tests/catalog/library.py) recovered a legacy record after interrupted replacement. The 0.22 module dismissed the new Hub notice and installed Skywire. Six CrankBench runs of the 1,200-point route peaked at 34,292 Lua bytes. Device FPS, physical writes and power loss remain unverified.

## Next task

Exercise [connected areas](ROADMAP.md#next) and offline resume in a playable game before extending the engine again.
