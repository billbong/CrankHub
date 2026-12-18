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
3. Run `make package` on Linux to test and create `build/CrankBench-0.2.1.zip` for the handheld. It includes the ARM binary, metadata and Lua license.

## Hardware test

1. For the Playdate account, upload the named release ZIP directly to [Sideload](https://play.date/account/sideload/). For USB, extract the ZIP. Connect via USB, enter [Data Disk mode](https://help.play.date/games/sideloading/) and copy the contained CrankBench.pdx directory into Games. Replace only the previous CrankBench build if present. Eject safely.
2. Launch CrankBench 0.2.1. The test runs automatically. Keep the device awake, avoid pausing and let the progress bar finish. There is no crank or button input required.
3. Photograph the whole final table, including all six OK or FAIL labels. If it crashes, record the displayed mode or error. Report OS version if known. One run is enough for the first check.
4. Optionally retrieve `Data/com.bruu.crankbench/bench-0.2.1.csv` in Data Disk mode. Each completed run attempts to overwrite this file. After a CSV write failure use the photo instead. No network connection is made.

Each pair is p50/p95 in microseconds. The six cases run in fixed order at refresh rate zero. Each update performs four complete simulation and rendering ticks, then displays the last one with the progress overlay. Timing excludes that overlay and screen presentation. Lua copy also excludes movement. OK means the final state and pixel hash matches the reference. If any row fails, diagnose correctness before comparing performance.

Validate a capture with `python3 scripts/check-device.py /path/to/bench-0.2.1.csv`. The CSV includes initialization time and requested Lua heap peak. Mock data under build is only for checking the output format. Hardware results must identify the device and firmware when available.
