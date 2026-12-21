# CrankHub · pocket arcade

CrankHub 0.17.0 is a pocket arcade for Playdate. The owner wants a playful miniature operating system. Pip, a small wind-up cabinet with a blinking face, is its mascot. The logo, launcher card, icon, launch image and skippable boot animation share the same drawing code. See [arcade.c](../src/arcade.c) and the [launcher builder](../scripts/launcher.py).

## Controls

| Where | Interaction |
| --- | --- |
| Library | Turn the crank roughly 65 degrees or press Left or Right to switch cabinets. A plays. B opens options. Up opens [Downloads](NETWORK.md). Down opens cartridge details on an external cabinet. |
| Options | Up or Down selects an item. A toggles sound or menu motion, opens Downloads or starts the benchmarks. B returns. The storage line shows game space used and occupied external slots. Settings last until the app exits. |
| Game download | B cancels. On the retry screen A requests the displayed revision from the start. B returns to the library. |
| [Blacktide](../games/blacktide/README.md) | D-pad moves, crank aims, cannon fires automatically. Press Left or Right to refit. |
| [Moonshift](../games/moonshift/README.md) | Crank moves the catcher. A widens the shield briefly. |
| Any game | Dock to pause. Undock to resume. A retries after a run. B closes the game and restores its cabinet. |

## Checking space and updates

Press **B** from the library to check game storage and slots. Per the owner decision this compact readout belongs only in Options. It refreshes on entry and requires no connection. See [download space](NETWORK.md#download-space) for what counts. Press **B** to return and **Up** to open Downloads. Review the catalog revision against the highest local revision before pressing **A** to install.

## Removing a cartridge

Highlight a USB or downloaded cabinet. Press **Down** at DOWN INFO to see its stamp, title, game ID and revision. Check the revision carefully. A removed game may no longer be available from its publisher.

- **Keep** is selected on entry and after waking the device. Press **A** on Keep or **B** at any time to return unchanged.
- Press **Right**, then **A** on Remove to free the selected slot. **Left** selects Keep again. Other revisions, active saves, backups and catalog evidence remain. The Hub selects the next cabinet at the same position, the preceding one at the end or Blacktide when no external games remain.
- If REMOVAL FAILED appears, return with **B** and check the file via Data Disk. Skipped files require Data Disk inspection.
- To resume verified progress, reinstall the same verified revision or a compatible newer one. Older revisions cannot use a newer save.

## Constraints

A rotating lighthouse beam and rising tentacles identify Blacktide. Satellites orbit a ringed planet on Moonshift's cabinet. Only the selected preview animates. The renderer draws both in native code with no active game or preview Lua state. The device's reduced-flashing preference starts the menu with motion reduced. Selecting a game launches it immediately.

The [session layer](../src/session.c) owns the active game. The two built-in games share one memory slot. Each session has a fresh Lua state. Closing a game checks tracked allocations, clears its session and frees the synth. Game input uses a sampled snapshot and a fixed 20 ms clock with at most four catch-up ticks. The device discards held movement on entry and resets the crank reference on return.

Both original titles ship with the application. Version 0.6.0 adds [USB cabinets](CARTRIDGES.md) after them, sorted by filename. Skywire uses the crank as an altimeter. Fly through 18 gaps and use A to shield the plane. Version 0.7.0 introduced signed downloads including Ricochet. Version 0.8.0 reads the independent catalog branch. A serves, crank or Left/Right moves the paddle. In 0.17.0 choose Sungrid from the development snapshot. Light all nine lamps by flipping crosses with A. See [the next milestone](ROADMAP.md#next-playable-milestone).
