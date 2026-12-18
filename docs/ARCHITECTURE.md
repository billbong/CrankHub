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

The SDK documents startup of a linked device binary and writes to the game's data folder. It provides no documented general-purpose native plug-in loader for downloaded games. Supporting C inside the installed application and accepting arbitrary native binaries over the network are separate capabilities. Benchmarks still run only trusted built-in code. The hub can fetch signed Lua games. Only the user can launch them.

## Transport and trust · prototype

The owner selected [a signed GitHub catalog branch and a private Docker mirror](NETWORK.md). Only the C hub can use the SDK HTTP client. Both paths use signed manifests and hashed packages, bounded staging, readback and installation without replacing an earlier revision. Custom LAN keys need manual fingerprint verification. Once installed, games share the trusted USB storage boundary and the restricted [Lua host](CARTRIDGES.md).

A future central service needs continuing key custody, freshness, update and recovery policies, save isolation and real-device interruption tests. Keep downloads separate from activation. A signature identifies the publisher and cannot guarantee safe behavior. Do not add general native plugin loading or arbitrary network calls to games.

## Open question for cartridge saves

[Retention is settled](VISION.md). Which cartridge may reopen a retained save within this hub installation? Build 8 has no game saves. Its [signed catalog](../src/feed.c) binds a filename and SHA-512 digest to an Ed25519 key. The [installer](../device/download.c) keeps only the package. Equal IDs and revisions occupy the same filename, so a second download cannot replace it. Different revisions can coexist. Neither the [package CRC](../src/package.c) nor the game ID proves who signed it.

**Recommended first step** · Let C key each save by the full SHA-512 of the validated package bytes at launch. Keep paths outside Lua. Old downloads and trusted USB copies work offline without changing the format. Byte-identical reinstalls recover progress even across sources. This deliberately treats identical bytes as one game regardless of signer. Any changed package, including a new revision or cover, starts separately and leaves the original save intact. No automatic transfer.

**Alternatives**

- **Per installation** · Assign a fresh local token to each install, including first discovery of legacy games. Bind it to the package digest. Even identical reinstalls through the hub start fresh, leaving retained saves disconnected. USB replacement with identical bytes between scans is indistinguishable.
- **Verified updates** · Retain the signed index and publisher approval, recheck the package offline and share only for the same full public key, game ID and explicitly compatible save format. A different key, including key rotation, stays separate. Legacy and USB packages stay in a separate digest namespace. Missing or invalid proof cannot unlock publisher saves. This requires new metadata, a compatibility rule and stable signing keys beyond today's disposable demo key.

**Tests before shipping** · Alternate two games across restart. Reinstall identical bytes, then vary content with the same ID and revision, revision alone, and signer alone. Check the selected policy for each case, including missing proof. Simulate interrupted writes and full storage. Verify both prior saves byte for byte after failures and uninstall. Only the separate deletion action may remove the selected save.

## References

- [Inside Playdate with C](https://sdk.play.date/3.1.2/Inside%20Playdate%20with%20C.html) sections 6, 7.4–7.6 and 7.14
- [Inside Playdate](https://sdk.play.date/3.1.2/Inside%20Playdate.html) sections 7.18 and 7.24
- [Lua 5.4 manual](https://www.lua.org/manual/5.4/manual.html) for allocator, protected calls and hooks
- [Playdate SDK license](https://play.date/dev/sdk-license/) and [Lua license](https://www.lua.org/license.html)
