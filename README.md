# CrankHub

A pocket arcade for Playdate. Play two built-in games, download three more over Wi-Fi and take them offline.

**[Download CrankHub 0.19.0 for Playdate](https://github.com/billbong/CrankHub/releases/download/v0.19.0/CrankHub-0.19.0.zip)** · [Releases](https://github.com/billbong/CrankHub/releases) · [Standalone games](pdx-releases/)

## Start playing

1. Upload the intact ZIP to [Playdate Sideload](https://play.date/account/sideload/). For USB, extract it and copy `CrankHub.pdx` to Games in [Data Disk mode](https://help.play.date/games/sideloading/).
2. Open CrankHub. Turn the crank or press Left or Right to pick a cabinet. Press **A** to play. Dock the crank to pause, undock to resume. **B** returns to the library.
3. For more games, press **Up → GitHub → A** in the library. Allow access, choose a game and press **A** to install. Launch it from its cabinet. Installed games work without Wi-Fi.

| Game | Where | How to play |
| --- | --- | --- |
| Blacktide | Built in | Steer with the D-pad and aim with the crank. The cannon fires automatically. Pick refits with Left or Right and survive the kraken. |
| Moonshift | Built in | Crank to catch 24 stars. A briefly widens the shield. |
| Skywire | Downloads | Fly through 18 gaps. Crank to change altitude and use A to shield the plane. |
| Ricochet | Downloads | A serves. Move the paddle with the crank or Left and Right. |
| Sungrid | Downloads | Select a lamp with the crank or D-pad. A flips it and its direct neighbors. Light all nine cells on five grids. |

## Manage games

- **B** in the library opens Options for sound, motion, storage and benchmarks. Six external slots share 32 MiB. Saves and backups are separate.
- **Downloads** labels new, newer, matching and older revisions as GET, UPDATE, INSTALLED and OLDER. Updates use another slot. On a connection failure, A retries from the start when offered. B cancels. Reopen GitHub to refresh listings. Compatible games can arrive without a Hub update. GitHub caching can delay changes.
- **Down** on an external cabinet shows details. Keep is the default. B cancels. Right then A removes just that revision. Keep a copy of USB or delisted games you may need again.
- **Progress** stays on the device after removal. Reinstall a verified game to use its record. Older builds cannot use a newer save. SAVE UNAVAILABLE means progress may be lost. Check free disk space and reopen the game. BACKUP KEPT means the damaged original was preserved and a fresh save started.

## Work on CrankHub

[Build and test](docs/DEVELOPMENT.md) · [Create a game](docs/GAME_DEVELOPMENT.md) · [Architecture](docs/ARCHITECTURE.md) · [Vision](docs/VISION.md)

[Agent instructions](AGENTS.md) · [Current handoff](docs/STATUS.md) · [Roadmap](docs/ROADMAP.md)
