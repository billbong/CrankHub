# Handoff

**Hub** · [CrankHub 0.23.1, build 27](https://github.com/billbong/CrankHub/releases/tag/v0.23.1). [GitHub Downloads](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet, Sungrid, Undertow, Raydash, Lantern and [Relay](GAME_DEVELOPMENT.md#relay).

**Stability hotfix** · 0.23.0 crashed on hardware during downloads and Game Info. The Linux module reproduced both failures with [a guarded callback stack](../tests/catalog/stack.py). [Receipt checks](../device/receipt.c) now share fixed scratch space. Save formats, installation evidence and game revisions are unchanged.

**Verified on Linux** · SDK 3.1.2, ARM stack reports, host tests, sanitizers, library and package checks. Fresh install, reinstall with an existing receipt and repeated Game Info all pass on a 16 KiB test stack. [Skywire next to Lantern](../tests/catalog/lantern.py) left both save generations unchanged through 32 alternating inspections. Physical hardware and device crash logs remain unavailable.

## Next task

[Retest on device](ROADMAP.md#open-work) when possible. Keep the regular feature decisions separate from this hotfix.
