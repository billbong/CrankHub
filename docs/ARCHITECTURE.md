# Architecture and decision log

## Accepted · C owns the game loop

Register a native callback during `kEventInit`. This bypasses the system Lua context. The experiment links a separate Lua core as native code and creates a fresh state for each active game or Lua benchmark case. Isolate Lua headers from SDK headers because both declare Lua types. The C engine owns the hardware, clock, memory, input and rendering.

## Accepted · one hub, many original games

One PDX is installed once. Store future cartridges in the hub's writable data directory. Each game targets a versioned subset of engine operations. Keep portable game state separate from resource handles. Close audio, release handles and discard the game arena on exit. The system menu belongs to the hub.

Planned game lifecycle: initialize, process fixed ticks using a sampled input snapshot, draw, pause/resume, save and close. A native batch API should make expensive work possible without hundreds of crossings per frame. Prioritize crank and buttons, 1-bit drawing, sprites, collision, audio and scoped saves. Add accelerometer, microphone, networking and other capabilities explicitly when needed.

## Implemented · first shared sessions

[CrankHub 0.5.0](HUB.md) uses a native shell, a shared [framebuffer renderer](../src/ink.c) and a [fixed-step session](../src/session.c) independent of library navigation. The device owns sound, buttons and crank sampling. Blacktide runs native simulation with embedded Lua spawn rules. [Moonshift](../games/moonshift/README.md) puts update and draw in Lua using a small prototype C API. CrankHub 0.6.0 adds the [local USB package reader](CARTRIDGES.md), bounded Lua allocator and per-call instruction and rendering budgets. The local prototype accepts only manually supplied trusted games. Its integrity check catches corruption without verifying identity.

## Accepted · broad Lua API with native services

Use the Playdate SDK as a coverage goal. Track supported operations, usage examples, costs and missing features by module. Full source compatibility with arbitrary SDK games is outside the goal. The same game-facing API must work in the library and [standalone host](GAME_BUILDS.md).

| Layer | Planned examples | Design constraint |
| --- | --- | --- |
| Device and game basics | Crank, buttons, clock, graphics, sprites, sound, saves, sensors | Scope handles and access to the active session |
| Higher-level operations | Physics bodies and contacts, particle emitters, animation timelines, steering and pathfinding | Configure from Lua, process groups in C, bound work and release pools on exit |
| Optional 3D | Evaluate the owner's extended Mini3D engine when supplied | Measure binary cost, RAM and frame time on hardware before choosing bindings |

The 3D source has not been supplied. Review its interfaces and distribution terms when available. Keep 2D development independent. Any shared native module needs to be present in both hosts for a game to use it. Expose supported capabilities to the build tools and validate them again at load time.

## Decision context · runtime experiments

Native C is the reference. Lua offers an existing language, tooling and flexible logic. The experimental VM executes seven arithmetic instructions per actor in a native loop or one dedicated batch opcode for all actors. The second test uses a separate bounded interpreter with conditional jumps and an in-bytecode enemy loop. Both execute trusted static programs. No compiler, external bytecode reader or validator exists. Its speed alone cannot justify building a language. Evaluate the cost of tests, debugging and maintenance alongside frame time and memory.

## Evidence · batch operations

In the first 0.2.1 hardware capture, direct C movement and one VM call into that same loop both took 73 microseconds at the median. One Lua call into that loop took 151 microseconds. Keep a batch API in the design. These numbers say little about individual game decisions, which motivates [the pursuit workload](BENCHMARK.md). The owner selected the hybrid design after reviewing the pursuit results.

## Accepted · C engine and downloadable Lua games

The 0.3.0 [hardware results](BENCHMARK.md) favor a C engine with an embedded Lua runtime as the first downloadable game format. The owner approved this architecture. The cartridge format remains open. Keep the experimental VM as a comparison during memory profiling. Defer a custom language unless representative games expose a bottleneck that native batch operations cannot resolve.

| Component | Direction | Distribution |
| --- | --- | --- |
| Engine and reusable fast operations | Native C for input, rendering, collision, audio, object pools and batch simulation | Linked into the hub PDX |
| Individual games | Lua for rules, level progression, triggers and rare decisions, plus assets and data | Versioned cartridge via the hub |
| Native games or specialized C functions | Optional static implementations behind the same engine interface | Hub update or separately built PDX |
| Downloadable games authored in C | Consider a portable target and interpreter only if source-language support is important | Separate feasibility and performance study |

Expose the same C operations to Lua through handles and bounded calls. A game can configure enemy behavior once and submit a group update each tick. Keep frequent state on the engine side and send events back for decisions. A new mechanic expressible with existing operations can ship in a cartridge. Adding a native operation requires a new hub build.

The SDK documents startup of a linked device binary and writes to the game's data folder. It provides no documented general-purpose native plug-in loader for downloaded games. Supporting C inside the installed application and accepting arbitrary native binaries over the network are separate capabilities. Benchmarks still run only trusted built-in code. The hub can fetch build-pinned Lua games. Only the user can launch them.

## Transport and trust · prototype

**Build 19 · keyless development** · Both [GitHub and private Docker](NETWORK.md) deliver the same immutable manifest. The Hub compares SHA-512 of the complete file with its compiled digest before reading rows. Each row pins a payload. A server cannot substitute another manifest or add games to an existing build. Catalog changes require a matching build during development. Retain the old index endpoint for earlier Hubs. No publisher prompt or signing operation is involved.

**Save compatibility** · The first 64 characters retain the prior storage namespace as an opaque identifier. The Hub accepts the two exact historical public snapshots only as offline evidence (catalog commits 611f659 and 18ef37c). It verifies the evidence digest, the matching package, game ID and revision. This preserves saves without rewriting installed files. Keep earlier snapshot digests for offline evidence when advancing development catalogs. Restore signatures before final release or dynamic hosting.

A future central service needs continuing key custody, freshness, update and recovery policies, save isolation and real-device interruption tests. Keep downloads separate from activation. A signature identifies the publisher and cannot guarantee safe behavior. Do not add general native plugin loading or arbitrary network calls to games.

## Download storage budget

**Owner decision · build 14** · The downloader allows a peak of 33,554,432 logical bytes across installed cartridges, their assets and temporary downloads. This is a disk policy. No RAM cap, reservation, eviction or change to package and slot limits. Account for all files under Cartridges, including hidden and nested files. Count the temporary pinned index while staging. Committed publisher evidence is metadata outside the game budget. Saves and recovery copies live separately.

The installer checks before requesting the game and again before writing. A stale package part is replaced in place, then the old proof part is replaced. Check the current pair, the incoming package alongside the previous proof part and the final staged pair. Compare by subtraction to avoid unsigned overflow. Directory traversal uses one 256-byte path and at most eight nested asset directories. Refuse an incomplete inventory. Assumes trusted USB storage and no concurrent writer. Physical disk space can still run out.

**Interrupted transfers · build 18** · RETRY is reachable only for transport failures and short responses during a selected package request. The pinned size fixes the exact wire length including the final newline. A short body cannot reach staging. Close and detach both callbacks before waiting for input. Retain the selected row, approved catalog and its evidence only within the current Downloads session. A repeats the slot, skipped-file and storage checks, requests access and resets the byte count before a new GET. Reuse the existing bounded buffer. Only a complete verified payload can enter staging. B leaves the session even if more bytes are ready in the same frame.

**Owner decision · build 17** · Show compact storage usage in Options only. The UI takes one snapshot on each entry using the downloader inventory. The current usage includes both existing partial files. Download checks still rescan and evaluate projected peak usage separately. No capacity is reserved. Comparison of pinned catalog filenames with discovered cabinets conveys revision information only and grants no publisher trust.

## Library removal

Build 16 keeps the existing per-revision cabinets. Only an explicit confirmation in the [library](HUB.md#removing-a-cartridge) requests removal. The platform reopens the indexed path, parses the package again and compares the ID, revision and checksum to the displayed cabinet. This assumes trusted local storage with no concurrent writer. One nonrecursive SDK unlink targets only that .crank file. The library rescans after success. No asset directory, evidence file, save or backup is touched. A retained index alone grants no progress access. This also avoids a second file mutation that could fail independently. Reinstalling through Downloads stages fresh evidence.

## Cartridge save continuity

**Owner decision** · CrankHub carries progress forward automatically to the newest successfully activated revision of a verified game. One game has one active save. The hub owns compatibility checks and migration. Games do not implement migration scripts. Uninstall keeps progress. Only a separate explicit deletion action may remove it.

**Owner decision · automatic recovery in build 15** · Only confirmed corruption of an identified, supported cartridge save qualifies. Preserve an unchanged recovery copy before creating a fresh active record automatically, without player input. Never overwrite a previous backup. If preserving the original fails, leave it active and retry later. Full storage, temporary read or write errors, missing identity and unknown formats must never trigger replacement. Retry temporary writes automatically during normal lifecycle events when possible. Standalone PDX games are unaffected.

**Recovery protocol** · Only launcher activation can recover. A complete 160-byte CHS record must have a supported schema, matching publisher, game ID, revision and verified digest, plus a failed CRC. A second read must match byte for byte. A damaged older record needs its exact verified build. Unknown lengths, conflicting identity, unrecognized headers or inconsistent reads block recovery. Normal migration of valid earlier records is unchanged.

With a single writer, stage the original in pending.tmp, verify readback, rename to the first confirmed absent numbered suffix (.sav.0001.bak through .sav.9999.bak) and verify it again. Reuse an identical backup after interruption. An unreadable backup or exhausted numbering blocks reset. Stage a fresh zero record, verify it and compare the active file with the original once more before replacement. Existing backups are never overwritten. There is no automatic restoration of points or unlocks. These records use the existing save schemas and stay outside the game budget.

**Retries** · Retry failed round-end writes on resume, unlock or clean exit. If the first write happens on exit, retry once before teardown. A failed activation or recovery retries at the next verified launch. No per-frame polling. Persistent failures can lose unsaved progress.

**Future signed catalog binding** · Use the full approved publisher public key and the validated package ID as the stable identity. Revision and signed package digest identify the active build. A filename, ID, CRC or short publisher fingerprint alone is insufficient. [Feed verification](../src/feed.c) already binds the listing to the signer and checks the exact package. The [installer](../device/download.c) retains the exact pinned index in `Evidence/<package>` for each new download. It keeps up to 1400 bytes plus a length while the transfer buffer is reused. Both files are staged and read back. The index is renamed first, then the new package. Failure between renames can leave an inert index without a package. This is not a two-file atomic transaction. Other revision paths remain intact. Legacy games without proof still launch. Offline save activation must independently check publisher approval and reverify the launched bytes. Signature validity alone does not grant publisher approval.

**Safe boundaries** · Missing proof (including legacy or USB-only installs), a changed publisher or unapproved rotation, and different bytes at the same revision cannot inherit the save. Require verified recovery or a separate owner-approved transfer policy. Block downgrades from reading or writing newer progress. Never silently reset or fork a save.

**Recommended data model** · Keep canonical typed progress with a hub schema version independent of game revision. Start with a bounded best score with stable meaning. Add conversions only for explicitly understood field semantics. Unknown schemas and incompatible game data block activation and preserve the prior game and save. Arbitrary Lua state cannot be translated automatically. The cartridge format remains unchanged.

**Internal storage trial** · [SaveFiles](../src/save.h) requires serialized writes and atomic replacement in one directory. One filename uses the full approved publisher hex and validated game ID. A 160-byte record holds CHS and a schema byte, publisher (64), ID (16), revision (4), verified package digest (64), progress (4) and CRC-32 (4). Schema 1 (0.9.0) remains unchanged for score-only writes. A positive unlock selects schema 2 with the 0–999999 score in the low 20 bits and the highest unlock in the high 12 bits. Schema 1 reads as unlock zero. Version 0.9.0 rejects schema 2, so downgrading cannot update that save. Integers are little endian. CRC detects damage only. Approval and package verification precede access. Only confirmed absence allows explicit creation. Never read pending.tmp as active. The Linux fixture flushes and syncs staging before readback and rename. This tests process interruption, not power-loss durability or Playdate rename semantics.

**Playdate adapter trial** · The optional [SDK adapter](../device/save_pd.h) reads only game data via kFileReadData. It accepts an independent approved publisher and checks retained `Evidence/<package>` against the launch bytes via the existing feed and package checks. A failed stat alone cannot authorize creation. Staging requires full write, flush, close and exact readback. SDK 3.1.2 documents overwrite on rename but makes no atomicity promise during power loss. The adapter never unlinks the old file. The normal Hub enables best scores and one optional milestone for verified official packages after the first successful frame. It reads the existing bounded Lua tick score and checkpoints improvements at a result or clean exit. No Lua file API is exposed. Package installation and subsequent save advancement are separate commits. Coordinated recovery remains open.

**Commit boundary** · Stage the new binding with validated progress privately, verify readback and publish them together. A failed or cancelled update must leave the prior record accessible and unchanged. Track physical power loss, full storage, reinstall and explicit deletion separately from the automated restart tests. A host memory transaction alone cannot prove those properties.

## References

- [Inside Playdate with C](https://sdk.play.date/3.1.2/Inside%20Playdate%20with%20C.html) sections 6, 7.4–7.6 and 7.14
- [Inside Playdate](https://sdk.play.date/3.1.2/Inside%20Playdate.html) sections 7.18 and 7.24
- [Lua 5.4 manual](https://www.lua.org/manual/5.4/manual.html) for allocator, protected calls and hooks
- [Playdate SDK license](https://play.date/dev/sdk-license/) and [Lua license](https://www.lua.org/license.html)
