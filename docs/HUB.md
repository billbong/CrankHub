# CrankHub · pocket arcade

CrankHub 0.8.0 is a pocket arcade for Playdate. The owner wants a playful miniature operating system. Pip, a small wind-up cabinet with a blinking face, is its mascot. The logo, launcher card, icon, launch image and skippable boot animation share the same drawing code. See [arcade.c](../src/arcade.c) and the [launcher builder](../scripts/launcher.py).

## Controls

| Where | Interaction |
| --- | --- |
| Library | Turn the crank roughly 65 degrees or press Left or Right to switch cabinets. A plays. B opens options. Up opens [Downloads](NETWORK.md). |
| Options | Up or Down selects an item. A toggles sound or menu motion, opens Downloads or starts the benchmarks. B returns. Settings last until the app exits. |
| [Blacktide](../games/blacktide/README.md) | D-pad moves, crank aims, cannon fires automatically. Press Left or Right to refit. |
| [Moonshift](../games/moonshift/README.md) | Crank moves the catcher. A widens the shield briefly. |
| Any game | Dock to pause. Undock to resume. A retries after a run. B closes the game and restores its cabinet. |

## Constraints

A rotating lighthouse beam and rising tentacles identify Blacktide. Satellites orbit a ringed planet on Moonshift's cabinet. Only the selected preview animates. The renderer draws both in native code with no active game or preview Lua state. The device's reduced-flashing preference starts the menu with motion reduced. Selecting a game launches it immediately.

The [session layer](../src/session.c) owns the active game. The two built-in games share one memory slot. Each session has a fresh Lua state. Closing a game checks tracked allocations, clears its session and frees the synth. Game input uses a sampled snapshot and a fixed 20 ms clock with at most four catch-up ticks. The device discards held movement on entry and resets the crank reference on return.

Both original titles ship with the application. Version 0.6.0 adds [USB cabinets](CARTRIDGES.md) after them, sorted by filename. Moonrush is a quicker 12-star variant with two lives. Skywire uses the crank as an altimeter. Fly through 18 gaps and use A to shield the plane. Version 0.7.0 introduced signed downloads including Ricochet. Version 0.8.0 reads the independent catalog branch. A serves, crank or Left/Right moves the paddle. See [the next milestone](ROADMAP.md#next-playable-milestone).
