# Architecture and decision log

## Accepted · C owns the game loop

Register a native callback during `kEventInit`. This bypasses the system Lua context. The experiment links a separate Lua core as native code and creates its state only during the Lua cases. Isolate Lua headers from SDK headers because both declare Lua types. The C engine owns the hardware, clock, memory, input and rendering.

## Accepted · one hub, many original games

One PDX is installed once. Store future cartridges in the hub's writable data directory. Each game targets a versioned subset of engine operations. Keep portable game state separate from resource handles. Close audio, release handles and discard the game arena on exit. The system menu belongs to the hub.

Planned game lifecycle: initialize, process fixed ticks using a sampled input snapshot, draw, pause/resume, save and close. A native batch API should make expensive work possible without hundreds of crossings per frame. Prioritize crank and buttons, 1-bit drawing, sprites, collision, audio and scoped saves. Add accelerometer, microphone, networking and other capabilities explicitly when needed.

## Open · choose a runtime after hardware data

Native C is the reference. Lua offers an existing language, tooling and flexible logic. The experimental VM executes seven arithmetic instructions per actor in a native loop or one dedicated batch opcode for all actors. It has no branches, validation, compiler or external bytecode reader. Its speed alone cannot justify building a language. Evaluate the cost of tests, debugging and maintenance alongside frame time and memory.

## Planned · transport and trust

Use HTTPS with user permission for one origin. Stream into a bounded staging area. Validate lengths, offsets, identifiers, compatibility, resource limits and a signed manifest covering payload hashes before activation. Keep the last working version recoverable. Separate versioned game data from persistent saves.

Never pass downloaded bytes to the current interpreter prototype. Before accepting external programs require instruction, memory and handle limits, checked host calls, deterministic cancellation and recovery tests. A signature identifies the publisher. It cannot guarantee safe behavior. Avoid general native plugin loading. Lua candidates should use restricted text input and explicitly granted host functions.

## References

- [Inside Playdate with C](https://sdk.play.date/3.1.2/Inside%20Playdate%20with%20C.html) sections 6, 7.4–7.6 and 7.14
- [Inside Playdate](https://sdk.play.date/3.1.2/Inside%20Playdate.html) sections 7.18 and 7.24
- [Lua 5.4 manual](https://www.lua.org/manual/5.4/manual.html) for allocator, protected calls and hooks
- [Playdate SDK license](https://play.date/dev/sdk-license/) and [Lua license](https://www.lua.org/license.html)
