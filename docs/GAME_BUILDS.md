# One game project, two outputs

**Owner decision** · One build command must produce both a CrankHub game package and a standalone Lua/C Playdate game from the same project. This is a design target. The current Makefile builds the CrankHub app and separate [USB cartridges](CARTRIDGES.md). Standalone game output remains open. Use Skywire for the first shared-payload experiment.

## Proposed developer experience

```sh
make game GAME=blacktide
```

The example illustrates the intended workflow after Blacktide has been ported. Command spelling and the package format remain open. Start with a small portable test game.

| Output | Contains | How it starts |
| --- | --- | --- |
| CrankHub cartridge | Manifest, Lua game logic and prepared assets | The installed hub checks compatibility and opens it from the library |
| Standalone PDX | The same game payload, a direct entry point, native C engine and embedded Lua | Launches the game from the Playdate home screen without CrankHub or a network connection |

Produce an upload-ready ZIP wrapping the standalone PDX as part of the same command. Keep the hub cartridge outside that ZIP. Building locally must not publish either artifact.

## Shared build path

1. Read one project definition with a stable game ID, title, version, build number, required API capabilities, Lua entry point and asset list. Validate it once. Prepare one game payload and compute its digest.
2. Emit the [cartridge](CARTRIDGES.md) for a compatible hub. Game-specific native binaries cannot be shipped inside it. If a required C operation is missing, report the missing capability before claiming success for both targets.
3. Link a minimal standalone host with the required native modules. Embed the validated payload. Use the same Lua bindings, clock, resource limits and session lifecycle. Omit the library, catalog and updater. Let each host handle exit and storage.
4. Derive the standalone metadata from the game project. Use `Bill B.` and a stable `com.bruu.<gamename>` identity distinct from CrankHub. Both outputs describe the same game revision. Advance SemVer and build number once per released game revision, independently of the hub version. Apply the [sideload checks](RELEASING.md) to the standalone ZIP.
5. Stage both results before reporting success. A broken standalone build must not leave a stale ZIP paired with a fresh cartridge. Keep game saves scoped to each installation. Any cross-installation migration needs an explicit design.

## Acceptance checks

- From a clean checkout, build both targets with one invocation and no game source edits. Verify identical Lua and asset digests and matching game revision.
- Replay the same input trace and random seed in each host. Compare game state and rendered game frames. Exclude host menus and transitions.
- Launch standalone offline on a device without the hub. Launch the same revision from the hub, exit to the library and start another game. Measure frame cadence, peak memory and teardown on both paths.
- Change a rule and an asset, rebuild once and verify both outputs reflect the change. The installed hub binary must remain unchanged for compatible games.

Blacktide 0.4.0 still implements most of its gameplay in C. Move game decisions into Lua and expose reusable C operations before calling it a portable cartridge. The two-output promise applies to games targeting the shared API.
