# CrankHub vision

Install one arcade on Playdate. Discover a game, download it once, turn off Wi-Fi and play it anywhere. The GitHub catalog delivers compatible games without another Hub sideload.

## What success feels like

A player opens CrankHub for a spare minute, recognizes a favorite by its cabinet and is playing again in a few button presses. They can also spend an evening exploring a deeper game, close the cover mid-journey and pick up offline tomorrow. Discovering a new game should feel as inviting as returning to an old one.

Build toward three experiences in this order unless Bill redirects the project.

1. **One game worth coming back to.** Give the player a memorable place, a skill to master with the crank and choices that change what happens next. Teach through play. Reward curiosity with optional routes, distinctive art and sound, and a satisfying ending. Keep brief arcade games available alongside deeper adventures.
2. **An arcade with a personality.** Make cabinets easy to recognize in motion and at rest. Show what a game feels like, what the controls do and whether progress awaits before the player commits. Keep play and discovery in the main menu, management in Options and diagnostics in CrankBench.
3. **A faster path from idea to playable game.** Prove the next game can reuse the previous game's camera, encounters, save handling or authoring tools. Package the same project for both hosts and deliver compatible content through the catalog. Spend engine work where it makes a second game easier to build.

## How to judge progress

Aim for ten times more playable value per weekly allowance. This is an ambition. Establish a baseline over the next two comparable work packages. For each, record the new player journey completed, what a second game reused, any extra sideload required and the main remaining risk. Include measured usage only when available. Use this evidence to decide what to repeat or cut. Commit counts, lines changed and release frequency describe activity.

When time is tight, drop optional breadth first. Keep a complete playable path, responsive controls, readable feedback, save safety and an offline return. A reproducible crash or lost progress takes priority over new content.

## Product principles

- **Playdate first.** Make the crank meaningful. Keep the monochrome screen legible. Give cabinets and transitions a playful character. Pip remains a local mascot.
- **Protect play.** Target 50 FPS with a 30 FPS floor during active play. Preserve input, hazard readability and simulation speed before optional effects. Consider memory, battery and download size.
- **Respect the library.** A cancelled update leaves the last working game playable. Progress survives removal. Players control installation and deletion. Keep storage information in Options.
- **One project, two outputs.** Shared logic and assets should produce both a Hub cartridge and an independently launchable Lua/C PDX in one command. Both run offline.
- **Easy to author.** A fresh Codex session should be able to build a new original game from the [author guide](GAME_DEVELOPMENT.md), runnable examples and tests. Bill guides major choices.
- **Grow through games.** Aim for broad SDK coverage through measured, versioned native services. Lua expresses the rules. Future apps can share the lifecycle. Games are the current focus.

See the [roadmap](ROADMAP.md) for priorities and the [architecture](ARCHITECTURE.md) for current limits.
