# CrankHub

A pocket arcade for Playdate. Play two built-in games, download eight more over Wi-Fi and take them offline.

**[Download CrankHub 0.24.0 for Playdate](https://github.com/billbong/CrankHub/releases/download/v0.24.0/CrankHub-0.24.0.zip)** · [Releases](https://github.com/billbong/CrankHub/releases) · [Standalone games](pdx-releases/)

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
| Undertow | GitHub | Crank to dive through 12 gates. A clears one mine. Skim two live mines to recharge. Press Up at the start to resume an unlocked area with zero points. |
| Raydash | GitHub | Aim the dotted line with the crank and press A to dash through stars. Avoid mines marked X. Up on the first map resumes the deepest unlocked map with zero points. |
| Lantern | GitHub | Sail with the D-pad to the flashing ring. Turn the crank until the beam reaches the target ring, then press A. Light three towers and salvage three optional crates marked +. |
| Relay | GitHub | Crank into the bright arc. Hold until all five bars fill, then tap A to lock each station. Up at BUOY resumes the furthest unlocked station with zero points. |
| Lockmere | GitHub | Find K with the D-pad. Match each lock with the crank and press A. Carry the pearl back to W. Press A at + for optional seals. |

Dock the crank or leave with B to save your voyage in Lantern. Your boat, cargo and next tower return automatically on the next launch. Finishing starts the next voyage from the harbor and keeps the record.

## Manage games

- **B** in the library opens Options. Check free library space and occupied slots here. Up to 20 external games share 32 MiB. The two built-ins, saves and backups are separate.
- **Manage Games** is the first item in Options. Press A, browse installed games with Up or Down, then press A for game ID, size, revision and verified save details. SAVE R is the game revision that wrote the record. FORMAT identifies the game’s custom save layout when available. The milestone is the game's unlock number.
- **Remove** from Game Info with **A → Right → A**. KEEP is the default. B cancels. The confirmation lists the total for all local copies. Back up unique USB games before removing them.
- **Up** in the library opens Downloads. Choose a source and scroll with Up or Down. A installs a GET or replaces older copies with an UPDATE. INSTALLED and LOCAL NEWER cannot be downloaded again. B cancels. On interruption, A retries from the start when offered. Reopen GitHub to refresh listings. GitHub caching can delay changes.
- **Newer games** can trigger a sideload notice in Downloads. Press A or B to dismiss it. CrankHub offers the newest compatible revision for each game. NEW HUB means you need a [newer Hub](https://github.com/billbong/CrankHub/releases/latest) to download that title. Existing installations stay playable.
- **One cabinet per game** always launches the newest valid local revision. Updates use the same slot, even at 20 games. Leave room for the incoming game and its temporary files.
- **Progress** stays on the device after removal. Reinstall a verified game to use its record. A matching catalog receipt is reused automatically. Older builds cannot use a newer save. SAVE UNAVAILABLE means progress may be lost. Keep your data folder intact. Check free disk space and reopen the game. A damaged installation receipt or missing proof of an earlier revision can also prevent saving. PREVIOUS SAVE RESTORED means the Hub recovered an earlier checkpoint. BACKUP KEPT means a fresh save started after preserving the old data. This can happen after damage or a change of save format.

If something goes wrong, note the message and code. N codes indicate network access or transfer issues, D codes identify download or installation failures, and S01 means the Hub could not safely save. No error report is sent.

## Work on CrankHub

[Build and test](docs/DEVELOPMENT.md) · [Create a game](docs/GAME_DEVELOPMENT.md) · [Architecture](docs/ARCHITECTURE.md) · [Vision](docs/VISION.md)

[Agent instructions](AGENTS.md) · [Current handoff](docs/STATUS.md) · [Roadmap](docs/ROADMAP.md)
