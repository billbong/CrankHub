# CrankHub vision

Install one hub on a Playdate. Browse an independent catalog over Wi-Fi, download a complete game, switch off Wi-Fi and play it. When a new game appears, open the hub and download it directly. A compatible new game or content update should never require a new PDX or a trip to the Playdate account.

## What success looks like

1. Install the hub once via USB or a Playdate account. Grant access to the catalog server.
2. Discover two genuinely different games, download both, then reboot offline. Each has its own rules, graphics, sound and saves.
3. Switch between them from the hub. An interrupted update leaves the last working game playable. CrankHub automatically carries one active save per verified game to its latest successfully activated revision. Removing a cartridge always keeps its progress. Deleting a save requires a separate, explicit action by the player.
4. Create a third game with Codex, test it locally, package it against the documented API and publish it to the independent catalog. The installed hub stays unchanged.
5. Build that same project once to produce both a hub cartridge and an independently launchable Lua/C PDX.

## Decisions from the owner

- **Next engine priorities.** After Sungrid, develop sprites and collision before grouping games in the library.
- **Native C engine, embedded Lua games.** Use C for timing, input, rendering, sound and frequent group operations. Let Lua express new rules and mechanics. Downloadable cartridges will carry logic and assets. Compatibility with arbitrary existing PDX games and native plug-in loading are out of scope.
- **Aim for 50 FPS whenever possible. Require at least 30 FPS in active play.** At 50 FPS the budget is 20 ms, at 30 FPS about 33.3 ms. Measure actual update cadence on a physical Playdate, including crowded scenes. Protect input, readable hazards and simulation speed before optional effects.
- **Game storage.** Allow up to 32 MiB in total for installed Hub cartridges, their assets and temporary downloads. Keep existing slot and package limits. Explain refusals and never evict games or reserve space. Saves and backups are outside this disk budget. Show usage and occupied slots compactly in Options only. Keep the library free of storage readouts.
- **Save recovery.** When a verified cartridge save is demonstrably corrupt, automatically preserve its exact bytes as a recovery copy and start a new active save without prompting. Never treat uncertain reads, write failures, full storage, missing identity or unknown formats as corruption. Retry transient writes automatically at normal lifecycle opportunities. Standalone PDX storage remains independent.
- **Playdate first.** Make the crank meaningful. Keep downloads, memory, CPU time and battery use in mind.
- **A playful home for games.** Design the [hub interface](HUB.md) like a miniature operating system. Give navigation, transitions and games their own character on the monochrome screen.
- **Broad Lua API.** Aim for the breadth of the Playdate SDK and add higher-level physics, particles, animation and game AI. Grow a versioned API in measured modules. Preserve native performance and avoid paying for inactive features.
- **One project, one command, two outputs.** Produce a [hub cartridge and a standalone Lua/C PDX](GAME_BUILDS.md) from shared game logic and assets. Both should work offline.
- **Games must be fun on their own.** The [first reference game](../games/blacktide/README.md) is a top-down survival shooter. Move with the left thumb, aim with the right hand on the crank and fire automatically. It exercises the platform without defining every future game's genre.
- **Codex is the authoring workflow.** A fresh session should be able to create and test a game from examples, documented capabilities, runnable checks and the repository handoff. The owner guides major choices.

## Catalog direction

During daily development, [GitHub and the private Docker mirror](NETWORK.md) serve immutable snapshots pinned in each Hub build. Bill paused signing to remove key handling from daily builds. Restore key-based signing before a final release or any dynamic catalog, whichever comes first. A Docker container on Bill’s server is a candidate for that service. Hosting and key custody still require agreement. Preserve offline play. Keep Pip as he is until the owner revisits the mascot.

## Long-term apps

The owner wants room for non-game apps using the same lifecycle. Keep the current work focused on games. One future idea is an optional pet-like companion that streams voice commands to the owner's own server running Codex. The owner explicitly deferred this idea. Do not start microphone capture, streaming, server integration or agent actions now. Pip is a local visual mascot only.

## Keep the project on course

CrankHub now has a local offline arcade. CrankBench remains the earlier benchmark app. GitHub Releases distribute the Hub. Standalone games ship in [pdx-releases](../pdx-releases/). The hub can read its pinned catalog snapshot over HTTPS. A continuously updated central feed remains future work. Keep releases and the in-hub catalog separate. Each benchmark should resolve a question about real games, and each engine feature should help a game or the library.

Read [STATUS](STATUS.md) for what exists today, [ROADMAP](ROADMAP.md) for milestones and [ARCHITECTURE](ARCHITECTURE.md) for technical boundaries. Update this document when the owner changes the goals.
