# Handoff · 2026-12-18

**Active phase:** 1. P1.1 host baseline and device build complete. Runtime choice open.

**Next task:** P1.2 in [ROADMAP](ROADMAP.md). Preserve the current control. Add a separate batch workload where Lua and VM each invoke one shared native movement function per tick. Add an export-only case for the 400 Lua table reads. Check state and frame parity, then report transfer cost separately. This can start without hardware.

## Evidence

- `make test` passed. All three modes matched across 1,320 ticks and 18 timed runs. [Protocol and CSV](BENCHMARK.md).
- `ASAN_OPTIONS=detect_leaks=0 make sanitize` passed on Linux. LeakSanitizer cannot inspect processes in this restricted workspace. Re-run with defaults on a compatible runner. The Lua allocation balance check passed.
- `make smoke` passed twice inside the packaged Linux module using mock callbacks. SDK 3.1.2 and ARM GCC 14.2.1 produced a device binary. The [build recipe](../device/README.md) restores dependencies when the cloud machine changes.
- No graphical simulator or physical Playdate run yet. The cloud workspace lacked an X display and the temporary path needed by Xvfb. Hardware timing, full RAM and startup behavior remain unverified.

## Scope

The current binary runs a trusted built-in benchmark. No live downloads, hub UI, untrusted bytecode, compiler or public server yet. See [architecture](ARCHITECTURE.md). Keep going with P1.2 while awaiting device data.
