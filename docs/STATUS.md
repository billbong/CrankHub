# Handoff

**Hub** · [CrankHub 0.25.0, build 31](https://github.com/billbong/CrankHub/releases/tag/v0.25.0). Both built-ins now save records and continue past their previous endings. All eight [catalog games](https://github.com/billbong/CrankHub/tree/catalog/feed) have updates with unchanged runtime requirements. See the [controls](../README.md#start-playing).

**Evidence** · [Endurance runs](../tests/games/endurance.h) cover 108 gates, three decks, 36 mine passes, Drift, Eclipse, mirrored dashes and sailing gusts. [Built-in records](../tests/games/builtins.py) survive a cold restart. [Lockmere](../tests/sdk/lockmere.inc) reaches 1,400 on both hosts. Guarded SDK replays include the [Raydash download sequence](../tests/catalog/after_raydash.py).

## Next task

Choose the [next original game](ROADMAP.md#next) and keep improving the existing library. [Retest on device](ROADMAP.md#open-work) when possible. The restart at Getting Catalog on OS 3.1.2 remains unconfirmed on hardware after the 0.23.2 network changes.
