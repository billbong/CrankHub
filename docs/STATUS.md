# Handoff

**Hub** · [CrankHub 0.26.0, build 32](https://github.com/billbong/CrankHub/releases/tag/v0.26.0). [Downloads](../README.md#manage-games) keeps the catalog open for single and batch installs. The games and save formats are unchanged.

**Evidence** · The [20-game replay](../tests/catalog/library.py) checks one index request across single installs, cross-page marking, an interrupted batch and completion. The [eight-game replay](../tests/catalog/upgrade_all.py) checks batch installs, updates, receipts and offline launches.

## Next task

Choose the [next original game](ROADMAP.md#next) and keep improving the existing library. [Retest on device](ROADMAP.md#open-work) when possible. The restart at Getting Catalog on OS 3.1.2 remains unconfirmed on hardware after the 0.23.2 network changes.
