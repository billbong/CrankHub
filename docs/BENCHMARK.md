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
