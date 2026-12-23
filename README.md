# CrankHub

A pocket arcade for Playdate. Play two built-in games, download eight more over Wi-Fi and take them offline.

**[Download CrankHub 0.26.0 for Playdate](https://github.com/billbong/CrankHub/releases/download/v0.26.0/CrankHub-0.26.0.zip)** · [Releases](https://github.com/billbong/CrankHub/releases) · [Standalone games](pdx-releases/)

## Start playing

1. Upload the intact ZIP to [Playdate Sideload](https://play.date/account/sideload/). For USB, extract it and copy `CrankHub.pdx` to Games in [Data Disk mode](https://help.play.date/games/sideloading/).
2. Open CrankHub. Turn the crank or press Left or Right to pick a cabinet. Press **A** to play. Dock the crank to pause, undock to resume. **B** returns to the library.
3. For more games, press **Up → GitHub → A** in the library. Allow access. Press **A** for one game or **Right → A** for all available games and updates. Press **B** twice to return to the library and **A** to play the last install. Installed games work without Wi-Fi.

| Game | Where | How to play |
| --- | --- | --- |
| Blacktide | Built in | Steer with the D-pad and aim with the crank. A fires a broadside. Choose refits with Left or Right. After the kraken, A starts a tougher voyage with your score. |
| Moonshift | Built in | Catch stars with the crank. A widens the shield. Hold Up during the first star for a narrower Focus arc and +50 on perfect catches. Each 24-star orbit restores one hull point. |
| Skywire | GitHub | Crank for altitude. A shields the plane. Thread the center for +50. Every 18 gates, repair one hit, recharge and fly into a new sector. |
| Ricochet | GitHub | A serves. Move with the crank or Left and Right. Catch P to pierce bricks. Chain breaks before the next paddle hit and clear the deck for another life. |
| Sungrid | GitHub | Select a lamp with the crank or D-pad. A flips a cross. Light all nine cells. Hold Up and tap A before the first move for five tougher Eclipse puzzles. |
| Undertow | GitHub | Crank to dive. A clears one mine. Skim two mines to recharge. Hold Down at the start for endless Deep dives or Up to resume a trench. |
| Raydash | GitHub | Aim with the crank and press A to dash. Rings preview stars or warn of mines in your path. Down before the first dash mirrors all six maps. Up resumes. |
| Lantern | GitHub | Sail with the D-pad. Tap A while moving away from towers for a gust. Inside a tower ring, line up the beam with the crank and tap A. Collect + for salvage. |
| Relay | GitHub | Crank into the arc, fill five bars and tap A. Down at BUOY starts Drift with moving targets. Up resumes a station. |
| Lockmere | GitHub | Find K, match each lock with the crank and press A. Bring P to W. Use A at both + seals, then at G in the northwest vault for an optional guarded crown. |

**Updating CrankHub** · Keep your data folder. Sideload the new Hub to get multi-select. Existing games and saves stay in place. The Docker mirror retains the original three games for testing.

Dock to see the saved best in the Hub. Lantern and Lockmere also save your journey on docking or clean exit. Finish to start fresh with the record intact. Scores stop increasing at 999,999. Play continues in endurance modes.

## Manage games

- **B** in the library opens Options. Check free library space and occupied slots here. Up to 20 external games share 32 MiB. The two built-ins, saves and backups are separate.
- **Manage Games** is the first item in Options. Press A, browse installed games with Up or Down, then press A for game ID, size, revision and verified save details. SAVE R is the game revision that wrote the record. FORMAT identifies the game’s custom save layout when available. The milestone is the game's unlock number.
- **Remove** from Game Info with **A → Right → A**. KEEP is the default. B cancels. The confirmation lists the total for all local copies. Back up unique USB games before removing them.
- **Downloads** opens with Up in the library. Choose a source, then browse with Up or Down. With nothing marked, A installs or updates the highlighted game. The list stays open on the same row. Reopen the source to fetch a fresh catalog.
- **Select games** with Left to mark or unmark a row across pages. Right selects every available game and update. Press Right again to clear all. A downloads marked games one at a time in catalog order. INSTALLED, LOCAL NEWER and NEW HUB are skipped.
- **Stop a batch** with B. Completed games stay installed. The rest stay marked while you browse. Press A to start the remaining downloads. On interruption, A retries the current game from the beginning when offered.
- **Newer games** can trigger a sideload notice in Downloads. Press A or B to dismiss it. CrankHub offers the newest compatible revision for each game. NEW HUB means you need a [newer Hub](https://github.com/billbong/CrankHub/releases/latest) to download that title. Existing installations stay playable.
- **One cabinet per game** always launches the newest valid local revision. Updates use the same slot, even at 20 games. Leave room for the incoming game and its temporary files.
- **Progress** stays on the device after removal. Reinstall a verified game to use its record. A matching catalog receipt is reused automatically. Older builds cannot use a newer save. SAVE UNAVAILABLE means progress may be lost. Keep your data folder intact. Check free disk space and reopen the game. A damaged installation receipt or missing proof of an earlier revision can also prevent saving. PREVIOUS SAVE RESTORED means the Hub recovered an earlier checkpoint. BACKUP KEPT means a fresh save started after preserving the old data. This can happen after damage or a change of save format.

If something goes wrong, note the message and code. N codes indicate network access or transfer issues, D codes identify download or installation failures, and S01 means the Hub could not safely save. No error report is sent.

## Work on CrankHub

[Build and test](docs/DEVELOPMENT.md) · [Create a game](docs/GAME_DEVELOPMENT.md) · [Architecture](docs/ARCHITECTURE.md) · [Vision](docs/VISION.md)

[Agent instructions](AGENTS.md) · [Current handoff](docs/STATUS.md) · [Roadmap](docs/ROADMAP.md)
