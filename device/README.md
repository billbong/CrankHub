# CrankBench on Playdate

## Linux x86-64 build

Install GCC, Make, Python 3, curl, tar, gzip, GNU coreutils, ARM GCC and newlib. Debian package names include `build-essential python3 curl ca-certificates gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-dev libnewlib-arm-none-eabi`. Use paths without spaces. The SDK and Lua sources stay outside Git.

Review the [Panic SDK license](https://play.date/dev/sdk-license/) before downloading. If accepted, run from the project root in Bash.

```sh
export PLAYDATE_SDK_LICENSE_ACCEPTED=yes
source scripts/setup-linux.sh
make clean
make test
make smoke
arm-none-eabi-size device/build/pdex.elf
```

The script verifies the initial archive hashes, extracts Playdate SDK 3.1.2 and Lua 5.4.8 to a sibling directory, builds the host Lua library and exports paths for this shell. Set `CRANKHUB_DEPS` to reuse a trusted local cache. If both are already installed, you can instead set `PLAYDATE_SDK_PATH` to the SDK root and `LUA_SRC` to the absolute Lua 5.4.8 src directory, then run `make device`. After changing toolchains or headers run `make -C device clean` before rebuilding.

The SDK's build rules produce `device/CrankBench.pdx` with an ARM binary and a Linux module. The device uses the Lua core without standard libraries. Newlib may warn about unsupported POSIX file operations through nosys. The benchmark uses no POSIX file I/O. Preserve the Lua license with the build. Do not commit generated files.

## Three levels of testing

1. `make smoke` uses dlopen and mock SDK callbacks to exercise the packaged Linux module twice. It catches unresolved symbols, bad digests, missing results and lifecycle errors. Its clock is fake.
2. Run `"$PLAYDATE_SDK_PATH/bin/PlaydateSimulator" device/CrankBench.pdx` in a graphical session for a visual check. Simulator speed is host-dependent.
3. Run `make package` on Linux to test and create `build/CrankBench-0.3.0.zip` for the handheld. It includes the ARM binary, metadata and Lua license.

## Hardware test

1. For the Playdate account, upload the named release ZIP directly to [Sideload](https://play.date/account/sideload/). For USB, extract the ZIP. Connect via USB, enter [Data Disk mode](https://help.play.date/games/sideloading/) and copy the contained CrankBench.pdx directory into Games. Replace only the previous CrankBench build if present. Eject safely.
2. Launch CrankBench 0.3.0. The test runs automatically. Keep the device awake, avoid pausing and let the progress bar finish. There is no crank or button input required.
3. Wait for the Pursuit page. Expect three OK rows plus Motion 6/6 OK. Press A to switch between pages. If it crashes, record the displayed mode or error.
4. Return `Data/com.bruu.crankbench/bench-0.3.0.csv` in Data Disk mode, or photograph the Pursuit screen. A second photo of Motion is useful if any check fails. Include OS version and model if available. Each completed run attempts to overwrite this version's CSV. No network connection is made.

Pursuit displays p50/p99, Motion p50/p95, both in microseconds. The CSV has all nine cases including timer controls, synchronization and callback intervals. For timing boundaries and reference hashes see [BENCHMARK](../docs/BENCHMARK.md). Investigate any FAIL before interpreting speed.

Validate a capture with `python3 scripts/check-device.py /path/to/bench-0.3.0.csv`. The checker also accepts the 0.2 format. Mock data under build is only for checking the output format.
