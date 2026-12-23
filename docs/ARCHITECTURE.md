# Engine and data boundaries

## Where changes belong

| Responsibility | Entry point |
| --- | --- |
| SDK lifecycle, sound, input and dispatch | [device/main.c](../device/main.c) |
| Library navigation and drawing | [arcade.c](../src/arcade.c), [ink.c](../src/ink.c) |
| Fixed-step simulation, pause, result and retry | [session.c](../src/session.c) |
| Lua allocator and lifetime | [lua_runtime.c](../src/lua_runtime.c) |
| Game bindings and budgets | [cart.c](../src/cart.c) |
| Built-in native example with Lua spawns | [tide.c](../src/tide.c), [tide_waves.c](../src/tide_waves.c) |
| Standalone entry point | [standalone/main.c](../standalone/main.c) |
| Synthetic workloads and comparison VM | [crankbench/src/bench](../crankbench/src/bench/) |

## Runtime

The SDK calls native C. CrankHub links its own Lua 5.4 core, separate from the SDK Lua context. One active game owns a fresh state. Keep its address stable because the allocator holds a pointer to the runtime. Close on errors, retry and exit. Check for zero live allocator bytes after closure.

The host samples input once per callback. The session runs 20 ms ticks with at most 80 ms of catch-up. A press on the first frame after wake or undock waits for the next tick. Launch and retry consume their own A presses. Docking suspends simulation. A displayed frame uses a 400 × 240 monochrome buffer, 52 bytes per row including padding. Clip to the visible area. The [game API](GAME_DEVELOPMENT.md#lua-api) defines script limits.

C owns timing, rendering, sound, storage and hot loops. Expose bounded operations to Lua for rules, progression and events. Keep per-frame work and allocation bounded. Scope future handles to the active session and free them on teardown. Standalone games share the session and renderer. [CrankBench](../crankbench/device/main.c) owns measurement, synthetic workloads and the comparison VM. The Hub and standalone games only keep the simulation clock.

## Downloads and installation

Only D-pad Up in the library opens Downloads. The [source picker](../src/arcade.c) stays local until A. The [downloader](../device/download.c) asks for access and requires HTTP 200. Completion and peer-close callbacks only set flags, even during GET or read. The update loop polls status, drains at most 2,048 bytes per frame through an aligned buffer, detaches callbacks, closes only if needed and releases once. Verification runs on the following frame. On interruption the Hub waits for input. A retries a selected game from byte zero after rechecking capacity. B cancels before further reads.

A verified index and its receipt bytes stay in memory until the player leaves the list. A row mask tracks pending downloads across pages. Preflight new slots for the selection, then transfer one game at a time. After publication and discovery, refresh all offers before starting the next transfer because cabinet order can change. Stop on failure or cancellation and retain unfinished marks in the list.

GitHub HTTPS supplies a fresh [catalog](../src/feed.c) per source confirmation. Branch writers control the games. The generated list checksum detects truncation and accidental damage. It cannot authenticate a publisher. The fixed prefix identifies the existing save namespace. The plain HTTP LAN mirror accepts only its compiled snapshot. Each row pins a filename, title, size and digest. The payload is single-line base64 with a final LF. A shared buffer holds the transfer or active package. Browsing uses static metadata. Launch rechecks the chosen file before executing Lua. Local storage assumes a trusted writer.

The GitHub index uses `CRANKDEV3`. Each listing prefixes the row with the required runtime level and either a dash for the current branch or a 40-digit lowercase Git commit ID. An ID has one current row followed by optional historical pointers with strictly decreasing revision and runtime. Keep the first supported row. If none qualifies, show NEW HUB and block the transfer. Show one dismissible notice when opening a catalog with newer requirements. A pointer can only change the commit segment of the fixed GitHub path. Verify the declared runtime against the package before staging. Resolve offline receipts by exact filename even after upgrading the Hub.

Both sources enforce 20 external game IDs and **32 MiB of logical disk usage** including installed cartridges, nested assets and temporary downloads. Exclude saves, backups and committed evidence. Report usage only on entry to Options. Check projected peak bytes before transfer and again before writing, including stale parts that coexist until overwritten. Never reserve space or evict games. Physical free space remains a separate constraint.

Stage the cartridge and verify its readback. Reuse a retained `Evidence/<package>` only if the receipt passes offline verification and its namespace, filename, title, size and digest match the incoming listing. This avoids a [reported device failure when renaming onto an existing file](https://devforum.play.date/t/file-rename-errors-if-target-file-exists/22840). A matching receipt needs no staging space. Check it again after the transfer if preflight relied on it.

Otherwise stage, read back and rename the new index before publishing the cartridge. Never unlink a committed receipt to force a rename. A failure in between may leave inert evidence. The old game stays playable through cancellation or a failed commit. After a successful update, verify the new file against the listing before retiring the previous copies. A failed cleanup can leave extra bytes on disk.

Discovery groups validated files by ID and chooses the highest numeric revision. Each cabinet holds the active byte count and the total for all copies. The bounded scan handles 64 canonical filenames, with room required for one incoming file. A larger USB collection requires cleanup in Data Disk mode. A skipped file blocks downloads. The 20-ID limit is separate from the 20-title, 13,312-byte GitHub feed. Downloads draws six rows per page and blocks matching and older offers.

Options → Manage Games uses a separate cursor for installed IDs. Opening Game Info rechecks the package and receipt once before reading the record. Require a matching receipt for a different save revision too. The read-only adapter has no write or rename callbacks and creates no directories. A first successful launch still owns migration and recovery.

Removal defaults to KEEP, including after wake. Explicit confirmation rechecks every selected filename, ID and checksum before unlinking any file. Remove older copies first and the newest last. A filesystem failure can leave a partial set. Refresh the library after unlink attempts. Neither removal nor cleanup touches saves, backups, receipts or other game IDs.

[Receipt verification](../device/receipt.c) runs synchronously on the update thread during install, Game Info, launch and earlier revision checks. One static buffer holds up to 13,312 bytes plus a separate parsed feed. Keep both off the stack and independent of live download and game bytes. Copy only the matching entry and publisher out, reject nested calls and preserve each caller’s independent checks.

## Save safety

[The adapter](../device/save_pd.c) verifies the retained index and exact launched bytes before [the save layer](../src/save.c) can access protected progress. The 0.17 LAN snapshot remains valid. The two original public snapshots from catalog commits `611f659` and `18ef37c` are accepted as offline evidence only. Preserve the existing namespace. A filename or CRC alone cannot establish identity.

The built-in games use stable score identities under a reserved all-zero publisher with revision 1. Their records use the same staged writes as downloads. Only the native launcher supplies these identities. Downloaded games still require independent receipts.

Each publisher and game ID has one logical record. Keep saves across removal. Stage writes in `Saves/pending.tmp`, flush, close and verify before publication. Require confirmed absence before creating a file. A failed activation retries on the next verified launch.

- **Scores and milestones** use a 160-byte CHS record with identity, revision, package digest, progress and CRC. Schema 1 stores a score. Schema 2 adds a monotonic 12-bit unlock above the low 20 score bits. If replacement fails with both files intact, move the previous record to a vacant `.undo` name. Publish and verify the staged bytes before retiring the rollback file. If interrupted with no active record, verify and restore the rollback on launch. Preserve a leftover rollback as a numbered backup before reusing its path.
- **[Game memory](GAME_DEVELOPMENT.md#game-memory)** uses schema 3. Two 424-byte files (`.sav.a` and `.sav.b`) alternate generations. Each holds the identity, packed progress, format, generation, 256 bytes of custom data and a CRC. Check both slots and the expected generation. Recheck the files after staging, retire only the inactive slot and publish to a vacant name. Keep the last good generation. A first upgrade from scores keeps the old file intact.
- **Updates** carry progress forward at the same format. A higher format backs up the active generation before applying an optional [migration](GAME_DEVELOPMENT.md#controlled-migration) or resetting custom data. Verify older receipts against publisher, ID, revision and digest. Block conflicting builds and downgrades.
- **Recovery** requires two identical full reads with a failed checksum, supported schema and verified identity. Preserve and verify the original in a numbered `.bak` before recovering from the remaining generation or starting fresh. Reuse an identical interrupted backup. Never overwrite a backup. Unknown layouts, ambiguous damage, missing evidence and inconsistent reads fail closed. Game Info only inspects the save.

[Process interruption tests](../tests/catalog/library.py) simulate filesystems that reject replacement. They cannot establish durability during physical power loss.
