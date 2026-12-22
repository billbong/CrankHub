# Handoff

**Hub** · [CrankHub 0.23.2, build 28](https://github.com/billbong/CrankHub/releases/tag/v0.23.2). [GitHub Downloads](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet, Sungrid, Undertow, Raydash, Lantern and [Relay](GAME_DEVELOPMENT.md#relay).

**Catalog hotfix** · On Playdate OS 3.1.2, 0.23.1 could open Options and install games, then restarted at Getting Catalog after Raydash. Source selection is local. [Network callbacks](ARCHITECTURE.md#downloads-and-installation) only mark completion or closure. No save, receipt or catalog change.

**Verified on Linux** · The [seven-game replay](../tests/catalog/after_raydash.py) finishes Raydash, repeatedly opens GitHub, adds Lantern and Relay, restarts and checks the original save byte for byte. It uses a guarded 16 KiB update stack for Downloads and exercises peer closure during GET and read. The 0.23.1 module fails the new callback re-entry assertion. The device reboot itself remains unconfirmed in the lab. Hardware and crash logs are unavailable.

## Next task

[Retest on device](ROADMAP.md#open-work) when possible. Keep the regular feature decisions separate from this hotfix.
