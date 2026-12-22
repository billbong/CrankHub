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

The host samples input once per callback. The session runs 20 ms ticks with at most 80 ms of catch-up. A press reaches only one tick. Docking suspends simulation. A displayed frame uses a 400 × 240 monochrome buffer, 52 bytes per row including padding. Clip to the visible area. The [game API](GAME_DEVELOPMENT.md#lua-api) defines script limits.

C owns timing, rendering, sound, storage and hot loops. Expose bounded operations to Lua for rules, progression and events. Keep per-frame work and allocation bounded. Scope future handles to the active session and free them on teardown. Standalone games share the session and renderer. [CrankBench](../crankbench/device/main.c) owns measurement, synthetic workloads and the comparison VM. The Hub and standalone games only keep the simulation clock.

## Downloads and installation

Only D-pad Up in the library opens Downloads. Only an explicit request in the Hub may contact GitHub or the private LAN mirror. The [downloader](../device/download.c) asks for access, requires HTTP 200 and reads at most 2,048 bytes per frame. On interruption it detaches callbacks, closes the connection and waits for input. A retries a selected game from byte zero after rechecking capacity. B cancels before further reads.

GitHub HTTPS supplies a fresh [catalog](../src/feed.c) per request. Branch writers control the games. The generated list checksum detects truncation and accidental damage. It cannot authenticate a publisher. The fixed prefix identifies the existing save namespace. The plain HTTP LAN mirror accepts only its compiled snapshot. Each row pins a filename, title, size and digest. The payload is single-line base64 with a final LF. A shared buffer holds the transfer or active package. Browsing uses static metadata. Launch rechecks the chosen file before executing Lua. Local storage assumes a trusted writer.

The GitHub index uses `CRANKDEV3`. Each listing prefixes the row with the required runtime level and either a dash for the current branch or a 40-digit lowercase Git commit ID. An ID has one current row followed by optional historical pointers with strictly decreasing revision and runtime. Keep the first supported row. If none qualifies, show NEW HUB and block the transfer. Show one dismissible notice when opening a catalog with newer requirements. A pointer can only change the commit segment of the fixed GitHub path. Verify the declared runtime against the package before staging. Resolve offline receipts by exact filename even after upgrading the Hub.

Both sources enforce 20 external game IDs and **32 MiB of logical disk usage** including installed cartridges, nested assets and temporary downloads. Exclude saves, backups and committed evidence. Report usage only on entry to Options. Check projected peak bytes before transfer and again before writing, including stale parts that coexist until overwritten. Never reserve space or evict games. Physical free space remains a separate constraint.

Stage the cartridge and verify its readback. Reuse a retained `Evidence/<package>` only if the receipt passes offline verification and its namespace, filename, title, size and digest match the incoming listing. This avoids a [reported device failure when renaming onto an existing file](https://devforum.play.date/t/file-rename-errors-if-target-file-exists/22840). A matching receipt needs no staging space. Check it again after the transfer if preflight relied on it.

Otherwise stage, read back and rename the new index before publishing the cartridge. Never unlink a committed receipt to force a rename. A failure in between may leave inert evidence. The old game stays playable through cancellation or a failed commit. After a successful update, verify the new file against the listing before retiring the previous copies. A failed cleanup can leave extra bytes on disk.

Discovery groups validated files by ID and chooses the highest numeric revision. Each cabinet holds the active byte count and the total for all copies. The bounded scan handles 64 canonical filenames, with room required for one incoming file. A larger USB collection requires cleanup in Data Disk mode. A skipped file blocks downloads. The 20-ID limit is separate from the 20-title, 13,312-byte GitHub feed. Downloads draws six rows per page and blocks matching and older offers.

Options → Manage Games uses a separate cursor for installed IDs. Opening Game Info rechecks the package and receipt once before reading the record. Require a matching receipt for a different save revision too. The read-only adapter has no write or rename callbacks and creates no directories. A first successful launch still owns migration and recovery.

Removal defaults to KEEP, including after wake. Explicit confirmation rechecks every selected filename, ID and checksum before unlinking any file. Remove older copies first and the newest last. A filesystem failure can leave a partial set. Refresh the library after unlink attempts. Neither removal nor cleanup touches saves, backups, receipts or other game IDs.

## Save safety

[The adapter](../device/save_pd.c) verifies the retained index and exact launched bytes before [the save layer](../src/save.c) can access protected progress. The 0.17 LAN snapshot remains valid. The two original public snapshots from catalog commits `611f659` and `18ef37c` are accepted as offline evidence only. Preserve the existing namespace. A filename or CRC alone cannot establish identity.

- One active record per namespace and game ID. Carry valid progress forward on the first successful activation of a compatible newer revision. Block downgrades and conflicting builds. Uninstall preserves progress. Deletion requires separate explicit action. Standalone storage is independent.
- A 160-byte CHS record holds schema, identity, revision, package digest, progress and CRC. Schema 1 stores a score. Schema 2 adds a monotonic 12-bit unlock above the low 20 score bits. Never infer arbitrary Lua state.
- Serialize writes. Stage in `pending.tmp`, flush, close, verify readback and rename in the same directory. Only confirmed absence permits creation. Retry transient writes on resume, unlock or clean exit when possible. Retry failed activation on the next verified launch.
- Recover automatically only after two identical full reads with a failed checksum, a supported schema and verified identity. For an older revision, require its retained catalog receipt to match the publisher, ID, revision and digest before starting fresh on the new build. Preserve and verify the original in a numbered `.bak` before resetting. Reuse an identical interrupted backup. Never overwrite another backup. Recheck the active bytes before replacement.
- Unknown formats, inconsistent reads, missing identity, full storage and I/O errors must preserve the active file. An interrupted-process test cannot establish durability during physical power loss.
