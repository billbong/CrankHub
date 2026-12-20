# CrankBench v1 · motion and transfer

## What the first test measures

Every runtime starts with the same 200 actors. For 120 warm-up ticks and 1,200 timed ticks, a synthetic crank delta drives integer movement with wraparound. Shared C code tests each actor against a stationary circle, emits up to 64 concurrent sparks and draws clipped sprites into a 400 × 240 monochrome buffer with a 52-byte stride. No external files or actual crank input are used.

- C loops over the actor array directly.
- VM dispatches seven instructions on local registers per actor. The outer loop runs in C.
- Lua executes the loop in a single protected call. C then reads 400 coordinates back from a flat Lua table. This cost is included in logic time.

The cases represent different interfaces. The gap includes loop ownership and data transfer. The VM only handles this trusted program. Comparing mature language runtimes requires more workloads.

## Verification and measurement

Run `make test` and `make sanitize`. Host verification compares state and every frame byte after every tick, checks bounds and verifies Lua allocation balance. The golden output is 1,320 frames, 7,625 hits and final digest `d23973d1`. Device checks use the final digest only. This is a regression fingerprint, never a package integrity check.

Run `make -s bench > build/results.csv` after building. Six repetitions rotate the starting mode. The monotonic timer includes its own overhead. Each row gives nearest-rank percentiles. Logic ends after position transfer. Frame includes logic, collisions, particles and rasterization. Neither includes display scanout, pacing, startup or hashing. Initialization covers state reset plus Lua loading when applicable. Lua peak counts requested heap bytes through its allocator. It excludes allocator metadata, C storage, stack and executable size.

## First Linux run · 2026-12-18

[Raw CSV](results/linux-x86_64.csv) · x86-64 cloud workspace, GCC 14.2, C11, -O2, Lua 5.4.8 static library. Median across the six per-run percentiles, in microseconds.

| Mode | Logic p50 | Logic p95 | Frame p50 | Frame p95 |
| --- | ---: | ---: | ---: | ---: |
| C | 0.361 | 0.371 | 1.752 | 1.843 |
| VM | 1.853 | 1.928 | 3.235 | 3.366 |
| Lua | 10.771 | 11.142 | 12.164 | 12.749 |

Peak Lua allocator demand was 19,077 bytes. Shared-host timings can fluctuate. The combined device build produced an 82,868-byte pdex.bin. ARM ELF section sizes were 117,412 bytes of text, 708 bytes of data and 14,200 bytes of BSS. These are build observations. A total RAM figure and isolated per-runtime sizes remain open.

## Device results

### Playdate · 0.2.1 build 3 · 2026-12-18

One owner-supplied run. The screenshot and CSV agreed on every visible value. Six matching final digests, `d23973d1`. Device revision and OS were not supplied. [Release](https://github.com/billbong/CrankHub/releases/tag/v0.2.1) built with SDK 3.1.2. Values below are microseconds except the last column. Rows are in execution order.

| Mode | Init | Logic p50 | Logic p95 | Frame p50 | Frame p95 | Lua heap peak (bytes) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| native | 1582 | 73 | 1024 | 223 | 1177 | 0 |
| vm | 203 | 148 | 1113 | 321 | 1262 | 0 |
| lua54 | 12364 | 7811 | 9451 | 8061 | 9690 | 17137 |
| vm_batch | 201 | 73 | 1034 | 231 | 1186 | 0 |
| lua_batch | 4500 | 151 | 1137 | 308 | 1301 | 3798 |
| lua_export | 11387 | 1239 | 1909 | 1441 | 2283 | 17137 |

The Lua batch logic median was about 52 times faster than the table-based movement plus transfer for this workload. The whole timed frame ratio was about 26. The direct C and VM batch logic medians were equal. The non-batch VM still uses a C outer loop. Several p95 values exceed their medians by roughly 1 ms. The origin is unknown. The capture alone cannot identify timer noise, interrupts or other causes. Compare with the new empty probe and repeat before attributing the gaps.

The prior test executed four timed ticks per display update. Frame time excludes presentation. Do not convert these medians into actual displayed FPS.

## CrankBench 0.2.0 · batch calls and coordinate transfer

The original three cases remain controls. Each additional case uses the same replay and native collision, particles and rasterization. The `native` control is also the direct batch baseline. The VM dispatches one trusted opcode per tick in `vm_batch`. In `lua_batch` a protected script calls the same C function once through a closure holding the current world. The world stays in C.

In `lua_export` the original Lua loop runs **before** timing starts. The logic timer then includes only 400 coordinate reads, conversions and stores, plus dispatch and timer overhead. During verification we invalidate both destination coordinates before every copy to detect skipped writes. The frame timer in this case excludes movement too. Compare this row only as a component measurement. Subtracting separate medians cannot precisely recover script-only time.

### Host measurements · 2026-12-18

[36 raw runs](results/linux-x86_64-v2.csv) on Linux x86-64, GCC 14.2 -O2 and Lua 5.4.8, using the same six-repetition method. Values are medians of per-run percentiles in microseconds. Each mode starts one of the six repetitions. These figures describe a shared cloud host.

| Device label | CSV mode | Logic p50 | Logic p95 | Frame p50 | Frame p95 | Lua heap peak in bytes |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| C | native | 0.361 | 0.386 | 1.733 | 2.193 | 0 |
| VM | vm | 1.878 | 2.113 | 3.245 | 4.352 | 0 |
| Lua | lua54 | 11.152 | 23.170 | 12.549 | 25.458 | 19,077 |
| VM batch | vm_batch | 0.361 | 0.371 | 1.733 | 2.424 | 0 |
| Lua batch | lua_batch | 0.401 | 0.505 | 1.778 | 2.388 | 5,662 |
| Lua copy | lua_export | 2.885 | 4.032 | 4.277 | 6.870 | 19,077 |

Coordinate export alone took about 2.9 microseconds at the median. Moving the whole loop and its state to C removes per-actor work from the script and avoids that transfer. The 0.040 microsecond median difference between Lua batch and direct C is too small to extrapolate to hardware. Branch-heavy individual decisions still need a separate comparison.

The combined ARM build contains an 83,912-byte pdex.bin. ARM ELF text/data/BSS sizes are 118,892 / 708 / 14,356 bytes. Only one Lua state is live at a time. The later 0.2.1 capture is documented above.

## CrankBench 0.3.0 · pursuit and timing controls

The six motion controls run first. Pursuit then runs C, VM and Lua in order. All three execute their own complete loop over 64 enemy slots for 60 warm-up and 600 measured ticks. Each enemy moves one unit per axis toward a target that jumps every 45 ticks. Contact respawns the enemy at a deterministic offset and starts a cooldown of 6–18 ticks. The VM uses load, store, arithmetic and branch instructions with a fixed dispatch limit. The embedded Lua code uses one protected call per tick.

An independent Python reference produces 218 respawns and a rolling digest of `7f24e21b` over the target and all slot fields after every tick, including warm-up. Host verification compares state and pixels on each tick. The pursuit device digest covers the state trajectory. The original motion digest covers final state and frame bytes. Both digests are computed outside the timer.

### Measurements

- On the device, the CSV contains p50, p95, p99 and maximum values. An empty reset/read probe precedes each measured tick. Its distribution is reported separately. No baseline is subtracted.
- Pursuit logic stops before Lua state export. Sync covers reading 256 integers from Lua into the renderer's input array. C and VM already use that array, so their sync measurement is a timing control. Frame covers logic, sync and drawing. The motion controls retain the original timing boundaries, with sync set to zero.
- Device gap is measured in **milliseconds** between update callback starts with the SDK millisecond clock. One callback runs four motion ticks or one pursuit tick. There are 300 motion gap samples per case and 600 pursuit gap samples per case. UI work and scheduling affect the gap. It is not a direct scanout measurement.
- The display defaults to pursuit p50/p99 in microseconds. A toggles motion p50/p95. See the [device guide](../device/README.md) for CSV retrieval.

### Linux host · 2026-12-18

[18 raw runs](results/linux-x86_64-v3.csv) with GCC 14.2, -O2 and embedded Lua 5.4.8. Each runtime starts two repetitions. The host empty probe is a pair of monotonic clock reads. The table shows medians of run medians in microseconds. Shared host scheduling affected tail samples. A separate device capture follows below.

| Mode | Logic | Sync | Frame | Lua peak (bytes) |
| --- | ---: | ---: | ---: | ---: |
| ai_c | 0.150 | 0.020 | 1.027 | 0 |
| ai_vm | 2.154 | 0.020 | 3.025 | 0 |
| ai_lua | 3.260 | 2.143 | 6.264 | 11162 |

The local combined ARM build uses 123,004 bytes of text, 708 bytes of data and 29,432 bytes of BSS. Most sample storage belongs to the instrumentation. These values do not measure total runtime memory.

### Playdate · 0.3.0 build 4 · 2026-12-18

One owner-supplied [0.3.0](https://github.com/billbong/CrankHub/releases/tag/v0.3.0) device run in fixed order. Model revision and firmware were not supplied. The device checker validated all nine rows. Motion produced `d23973d1` in all six cases. Pursuit produced `7f24e21b` in all three. The summary below is derived from the measurements. All time columns use microseconds except the last column, which uses milliseconds.

| Mode | Logic p50 | Sync p50 | Frame p50 | Frame p95 | Frame p99 | Frame max | Lua peak (bytes) | Gap p50 / p99 (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| native | 75 | — | 227 | 1193 | 1576 | 1738 | 0 | 20 / 20 |
| vm | 150 | — | 320 | 1260 | 1752 | 2357 | 0 | 20 / 20 |
| lua54 | 6492 | — | 6773 | 7977 | 8497 | 8860 | 17137 | 26 / 28 |
| vm_batch | 77 | — | 226 | 1197 | 1597 | 1747 | 0 | 20 / 20 |
| lua_batch | 152 | — | 390 | 1283 | 1704 | 2663 | 3798 | 20 / 20 |
| lua_export | 1275 | — | 1522 | 2464 | 2814 | 3494 | 17137 | 26 / 28 |
| ai_c | 36 | 4 | 150 | 1076 | 1619 | 1641 | 0 | 20 / 20 |
| ai_vm | 192 | 4 | 299 | 1218 | 1793 | 2430 | 0 | 20 / 20 |
| ai_lua | 1539 | 407 | 2063 | 3203 | 3591 | 4189 | 9186 | 20 / 20 |

Motion includes four ticks per callback. Its sync field is unused. Lua export skips movement inside its timed region but still advances the simulation before each measurement. The Lua batch median of 152 µs for movement was close to the previous run's 151 µs. Full Lua movement including transfer took 6,492 µs this time, versus 7,811 µs previously. The 42.7× ratio between motion logic medians in 0.3.0 describes this particular change in loop ownership and transfer cost.

Pursuit uses one tick per callback. The Lua logic median was 1,539 µs plus a separately measured median of 407 µs for copying 256 fields. The measured frame median was 2,063 µs and p99 was 3,591 µs, about 10.3% and 18.0% of a 20 ms budget. Percentiles of separate components are not additive. The maximum measured Lua work time was 4,189 µs. Actual callback gaps for C and VM reached 21 ms and Lua reached 20 ms. Display work, other game systems, assets and sustained loads still need full-game tests.

The empty probe had a median of 1 µs in every case and maxima from 1,002 to 1,011 µs. The pursuit empty p99 was 3–8 µs. This shows that occasional millisecond spikes occur even without game work. It does not identify their cause or explain every slow tick. Retain the raw percentiles without subtracting a fixed correction.

Lua's pursuit state initialized in 11,182 µs and its allocator requested at most 9,186 bytes. The counter excludes linked code, stack, engine resources and allocator overhead. These values alone cannot settle the memory budget.

## Blacktide on hardware · first completed run

The owner returned a photo after the [CrankBench 0.4.0 build 5](https://github.com/billbong/CrankHub/releases/tag/v0.4.0) playtest. The screen shows DAWN BREAKS, wave 4, 8,910 points, 113 kills, AVG FPS 50, LOW FPS 50 and MAX MS 0020. The device revision and OS were not reported. The photo stays private.

This run met the 50 FPS target through the boss. The counters measure active callback intervals. LOW FPS uses the lowest rounded rate in consecutive complete windows of at least one active second. The largest observed interval was 20 ms. See [measurement details](../games/blacktide/README.md#performance-check). C handles simulation and drawing while bundled Lua selects spawn groups. Repeat the test after moving more rules to Lua. This run does not measure cartridge loading, memory headroom or other games.

## Skywire on hardware · USB cartridge

The owner confirmed the 0.6.0 USB workflow. The supplied Skywire photo shows ALL CLEAR, 18/18 gates, three hull marks and 2,510 points. AVG 50 FPS, LOW 49 FPS and MAX MS 46. LOW is the lowest completed measurement window of roughly one second. A 46 ms callback gap exceeds the 33.3 ms budget for a single frame at 30 FPS. One run cannot establish a strict floor or explain that gap. This is separate from network installation and Ricochet testing.

## GitHub installation on hardware

The owner confirmed that installation over Wi-Fi from GitHub worked on his Playdate. He recalls roughly 49 FPS as the minimum. This predates 0.8.0 build 9. The exact build, game, setup and reading are unknown. Keep this recollection separate from the Skywire USB photo and exclude it from performance thresholds.

## Ricochet host frame budget

With the host Lua build configured, run `make ricochet-budget > ricochet-host.csv` from the repository root. This opt-in Linux test builds revision 1 locally and needs no SDK. The first session warms up and records 100 reference images. Six fresh sessions use seed 7, a stationary crank, synthetic 20 ms input steps, A at tick 1 and right held on ticks 37–65. The first brick awards 100 points at tick 36. The paddle catches the ball at tick 73. The test checks the active phase, cue sequence, score and every measured framebuffer byte. A mismatch stops the report. The reference tests repeatability within the run.

Each row reports nearest-rank p50, p95, p99 and maximum in microseconds. CLOCK_MONOTONIC brackets session_frame, including native scheduling, embedded Lua update and drawing through C primitives, timer overhead and any host preemption. Loading, initial draw, frame comparisons, sound playback, display transfer and pacing are excluded. The last two columns count durations strictly above 1/50 and 1/30 second using integer nanoseconds. A boundary check covers 20,000,000 and 33,333,333 ns and one ns above each. These are host work durations. Synthetic timestamps cannot establish callback cadence or Playdate FPS.

Run `make check-ricochet-budget` for the deterministic counter check alone. It uses the host build dependencies but needs no cartridge or timer samples. The four boundary values must yield three overruns at 50 Hz and one at 30 Hz. Mixed durations of 34, 20, 21, 33, 104 and 20 ms must yield four and two. The report also runs these checks before measurement. Actual host timings never determine pass or fail.

Initial x86-64 cloud run on db36ed7 with the new host target, GCC 14.2.0, C11 -O2 and Lua 5.4.8: medians of six per-run p50/p95/p99 values were 20.09/21.58/39.92 µs. The largest single frame was 131.17 µs. Neither threshold was exceeded in 600 samples. Shared-host results vary. Keep sanitizer timings separate.

On hardware, follow the [Ricochet checklist](../device/README.md#hardware-test) for three offline runs on the same device, OS and build. Record AVG, LOW and MAX MS per run. Investigate gaps over 20 ms and especially over 33.33 ms even if the window average looks healthy. The device display measures callback intervals across the run and cannot attribute a delay to this 100-frame segment.

## Isolated ARM pursuit sizes

After [Linux setup](../device/README.md#linux-x86-64-build) run `make -s backend-sizes` from a clean checkout. The target checks `./build/bench --verify-arena` against `python3 tests/arena_reference.py` before printing CSV. Linux compares the state and rendered pixels every tick across C, VM and Lua. The independent oracle checks 660 ticks, 218 respawns and trajectory digest `7f24e21b`.

Two runs on a15265f plus this probe gave identical GNU size Berkeley columns in bytes. Each ARM link starts in a fresh temporary directory. Playdate SDK 3.1.2, ARM GCC 14.2.1, binutils 2.44, Lua 5.4.8, SDK default `-O2` and section garbage collection.

| Linked pursuit ELF | Text including read-only data | Data | BSS |
| --- | ---: | ---: | ---: |
| Native C | 1292 | 0 | 4 |
| Embedded Lua | 115100 | 708 | 324 |
| Lua minus C | 113808 | 708 | 320 |

Both [link probes](../tests/backend_size.c) use the standalone SDK flags and setup shim, the same 64-slot arena initialization, target sequence, native drawing to the SDK framebuffer and state hash. The C loop runs directly. Lua includes its core, source parser, embedded pursuit script, allocator, protected calls, slot export and teardown. The difference includes any extra linked library code and alignment. The [report](../scripts/backend_sizes.py) checks retained symbols and rejects the other simulation loop or VM.

This measures the initial cost of linking each implementation alone. The hub already includes Lua. These numbers cannot price another game or predict a native cartridge design. The probes omit the launcher, loader, networking and timing buffers. Only host parity ran. The ARM ELFs are link-only, with no PDX packaging or device execution. BSS excludes the local pursuit state on the stack and dynamically allocated Lua blocks. No stack or heap peaks, total RAM or frame rates were measured.

## ARM size baseline

Run `make -s arm-sizes` in a clean checkout after [Linux setup](../device/README.md#linux-x86-64-build). The final four stdout lines are CSV for the header, Hub, Skywire and Ricochet. The table below retains the earlier four-target measurement. The normal hub build goes under device/. Temporary archives and standalone builds leave retained game and release ZIPs untouched. No publication or hardware connection is involved.

Baseline in bytes from `aae5eff` plus the reporting target and script, Linux, Playdate SDK 3.1.2, Lua 5.4.8, ARM GCC 14.2.1 and GNU binutils 2.44. Standalones use local Test identities.

| Target | ZIP | Device PDX | pdex.bin | Other PDX files | Cartridge | ELF text | data | BSS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CrankHub | 127173 | 126978 | 124361 | 2617 | — | 174380 | 724 | 59848 |
| Skywire | 100015 | 100066 | 98855 | 1211 | 3359 | 143044 | 708 | 6724 |
| Ricochet | 99755 | 99809 | 98596 | 1213 | 2575 | 142276 | 708 | 6724 |
| Moonrush | 98939 | 98979 | 97766 | 1213 | 3658 | 143348 | 708 | 6724 |

ZIP includes container overhead and can vary with compressed buildtime metadata. Device PDX sums uncompressed sideload entries, excluding simulator libraries, filesystem allocation overhead and user data. Other files include the manifest, license and any launcher art. Cartridge is the separate hub download size. The standalone already embeds that payload.

GNU `arm-none-eabi-size` Berkeley columns group linked ELF sections. Text includes read-only content. Data is initialized writable storage. BSS is zero-initialized storage. These columns overlap the packaged program conceptually and must never be added to PDX bytes. They do not measure loaded RAM, heap, stack or FPS.

Inspect `arm-none-eabi-nm --size-sort --print-size --radix=d device/build/pdex.elf`. The largest hub BSS entries were the benchmark samples (24000 bytes) and shared cartridge/download buffer (22026 bytes). Together they account for 77% of BSS. Before changing either, measure on one Playdate and OS with the same build at idle, during cartridge launch, in active play and after repeated returns. Record allocator high-water marks separately from Lua-only counters and static storage. Total device RAM remains unmeasured.

## Host Lua cartridge teardown

Run `make cartridges build/test-hub && ./build/test-hub` from the root. On Linux x86-64 with GCC 14.2.0 and Lua 5.4.8, the [host test](../tests/hub.c) on the 633115c runtime alternated Skywire and Ricochet for 100 sessions using the same session and input buffer. Each session uses seed 7, an initial draw and 110 synthetic 20 ms steps at 90 degrees. Skywire boosts on step 90. Ricochet serves on step 1 and moves right on steps 37–65. Each game must score before exit.

Maximum requested Lua bytes across 50 sessions per cartridge:

| Cartridge | After initialization | After step 110 | Lifetime peak | After every close |
| --- | ---: | ---: | ---: | ---: |
| Skywire | 17622 | 17622 | 18295 | 0 |
| Ricochet | 13894 | 13894 | 14374 | 0 |

`lua_track` counts the requested sizes of live Lua blocks, adjusting for successful resizes and frees. The peak includes initialization. `session_close` checks the balance after `lua_close` and before clearing the session. Every close must pass. The observed byte counts are descriptive, with no new fixed limits. These counters exclude native buffers, allocator overhead, fragmentation, stack and static ARM BSS. They cannot establish process RSS, actual heap peaks or device RAM. See the Ricochet retry trace below for longer play.

### Ricochet retries and collection

The same host command runs two six-round traces on revision 1, starting at seed 7. Leave the paddle centered and tap A on odd ticks at synthetic 20 ms intervals. Each round must reach three serves, three losses and 600 points. Two re-serves stay within the same Lua VM. After game over, A makes `session_frame` close the VM (checking the allocator balance) and create another. Each trace includes five such retries. A full game restart in one VM is outside the existing game lifecycle.

Linux x86-64, GCC 14.2.0, Lua 5.4.8, runtime unchanged from aae5eff. Each row repeated in all six rounds. Values are requested Lua bytes.

| Trace | After initial draw | Before serves 1/2/3 collection checkpoint | After checkpoint | Game over | Peak |
| --- | ---: | --- | --- | ---: | ---: |
| Normal GC policy | 13894 | 13894 / 13894 / 13894 | unchanged | 13894 | 14374 |
| Test-only full GC at each serve | 13894 | 13894 / 11608 / 11608 | 11544 / 11544 / 11544 | 11608 | 14374 |

The first forced collection released 2350 bytes after startup. Later collections each released 64 bytes. The test allows first-serve warmup and requires the third post-collection balance to be no greater than the second. No sustained growth appeared at these checkpoints. The normal trace leaves Lua's collector alone and does not count its cycles. This short trace cannot establish long-term device memory usage or justify a runtime GC policy change.

## Optional hub Lua memory trace

With the [Linux SDK setup](../device/README.md#linux-x86-64-build), run from the repository root:

```sh
make -o download-test smoke
make lua-memory-pdx
# Substitute the unique directory printed by the second command.
./build/module --lua-memory build/lua-memory-XXXXXX/LuaMemory.pdx/pdex.so
```

The second command builds in a temporary sibling of device/ with HUB_LUA_MEMORY enabled for ARM and Linux. It retains a separate Lua Memory Test PDX (0.0.1 build 1, invalid.example.crankhub.luamemory.test). Production metadata and SDK build directories are untouched by this command. The first command prepares the regular host runner and trusted local cartridges, excluding download tests.

SDK 3.1.2 documents system->logToConsole in *Inside Playdate with C* and USB device console output under print() in *Inside Playdate*. No documented C system counter for total heap use was identified. The trace reports requested embedded Lua bytes for external cartridges only. Logging can perturb timing. Do not benchmark FPS with this build.

### Future hardware procedure

1. Record the commit, SDK, Playdate model and OS. Copy only the diagnostic PDX to Games via Data Disk. Eject, launch once and quit. In Data Disk mode create Data/invalid.example.crankhub.luamemory.test/Cartridges/ if needed and copy the freshly built build/ricochet-1.crank. Eject safely.
2. Keep USB connected outside Data Disk mode. Open the SDK Simulator console and capture device output (blue) from before launch. Start Lua Memory Test on the handheld. Filter for `cart-lua`. Idle means no cartridge VM at initialization.
3. Select Ricochet, start it, undock and serve with A. Wait for the first 100 points, then press B to return before game over. Repeat three times. Keep the raw lines in order. Missing lines are incomplete evidence.
4. Entry follows successful package initialization. Active marks the first positive score of that launch. Exit samples just before teardown. Closed reports zero only after session_close confirms the allocator balance before reset. The lifetime peak resets on full retry. Leaving before scoring omits active.

Linux mock on the da46b56 runtime plus the probe, Lua 5.4.8, SDK 3.1.2: Ricochet reported 13894 live and 14374 peak bytes at entry, active and exit. Close passed with zero. No device capture yet. These values exclude SDK allocations, allocator overhead, native buffers, stack, static BSS and total device RAM.
