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

Pending. For each pass record revision, physical model, OS, SDK, compiler, order, mode, digest, init time, logic and frame percentiles, Lua peak and anomalies. See [device instructions](../device/README.md).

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

The combined ARM build contains an 83,912-byte pdex.bin. ARM ELF text/data/BSS sizes are 118,892 / 708 / 14,356 bytes. Only one Lua state is live at a time. No physical device results yet.
