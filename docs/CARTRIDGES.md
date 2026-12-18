# Local game packages · working draft

The first proof is a change to game rules on a Playdate without a new hub build. A local file transfer isolates loading from network delivery. This is a design sketch, with no stable file extension, encoding or public API yet.

A cartridge is one of [two outputs from the same game project](GAME_BUILDS.md). Declare which API modules the game needs so the hub can detect missing support before launch. The standalone host bundles the matching engine operations.

## What lives where

| Installed C engine | Per-game package | Per-game writable data |
| --- | --- | --- |
| Clock, buttons, crank, drawing, collision, sound, resource handles and Lua host | Stable game ID, title, version, required engine API, Lua entry point, asset index and assets | Settings and saves scoped to the stable ID across compatible updates |

The hub owns the system menu and all device access. Start one game at a time. Pass an input snapshot to each fixed tick. Let Lua choose game rules and request bounded native operations. On return or failure, stop sound, release resources, close the Lua state and restore the menu. Never give a game direct file paths, network access or native code loading.

## Order of proof

1. Verified on the host in 0.5.0. Switch two trusted built-in sessions through one lifecycle. Alternate them 100 times on the host. Check that tracked allocations and live handles return to baseline and no held input, sound or timers leak across games.
2. Build two small packages with different mechanics using the same API. Reject invalid lengths, unsupported versions, missing assets and excessive resource requests before starting. Set memory and execution budgets and test runaway scripts. Keep test packages local and trusted.
3. On the same installed PDX, replace one package with a revision changing a visible rule and an asset. Reboot offline. Confirm the new behavior, an unchanged second game and separate saves. Reject a truncated update and retain the working copy.
4. Only after the local proof, discuss format stability and catalog ownership with the owner. Use the same validation for staged HTTPS downloads, with publisher authentication before activation.

Blacktide currently uses game-specific C for most mechanics. Changing its Lua wave schedule alone would prove data loading but would leave new genres dependent on engine changes. Use a second game to expose missing general-purpose operations.
