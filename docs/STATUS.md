# Handoff

**Hub** · [CrankHub 0.23.3, build 29](https://github.com/billbong/CrankHub/releases/tag/v0.23.3). [GitHub Downloads](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet, Sungrid, Undertow, Raydash, Lantern and [Relay](GAME_DEVELOPMENT.md#relay).

**Maintenance** · [Score migration](../src/save.c) checks the previous receipt before rebinding progress. S01 warns if an installed game's receipt is present but invalid. Wake and undock retain the first A press. A stale HTTP 404 keeps its refresh instruction. The release gate now decompresses the ARM image before publishing.

**Regression checks** · [Save tests](../tests/saves/save_update.py) compare files across missing, mismatched and truncated receipts. The [Raydash replay](../tests/catalog/after_raydash.py) runs the full seven-game scenario on a guarded 16 KiB Linux update stack. [Beacon](../tests/direct/preview_test.py) locks two targets in both hosts. No save format, catalog payload or game revision changed.

## Next task

[Retest on device](ROADMAP.md#open-work) when possible. The reported restart at Getting Catalog on Playdate OS 3.1.2 remains unconfirmed on physical hardware after the 0.23.2 network changes.
