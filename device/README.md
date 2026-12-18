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
3. For an offline test, extract the device ZIP and copy the contained CrankBench.pdx directory to Games in [USB Data Disk mode](https://help.play.date/games/sideloading/). Eject safely and launch CrankBench. The benchmark runs automatically. Keep the device awake and avoid pausing. A moving dot field is expected. Wait for the summary, then photograph the three rows or capture console output. Restart for another pass.

The build runs native, VM and Lua in that order with refresh rate zero. Each row shows logic p50/p95, frame p50/p95 in microseconds, and OK or FAIL for the final digest. Console output adds init time and Lua heap peak. Stop interpreting timings if any mode fails. Record the model and OS with the results. Varying the run order and actual input capture are follow-up work.
