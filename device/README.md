# CrankHub on Playdate

## Linux x86-64 build

Install GCC, Make, Python 3, curl, tar, gzip, GNU coreutils, ARM GCC and newlib. Debian package names include `build-essential python3 openssl curl ca-certificates gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-dev libnewlib-arm-none-eabi`. Use paths without spaces. The SDK and Lua sources stay outside Git.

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

The SDK's build rules produce `device/CrankHub.pdx` with an ARM binary and a Linux module. The device uses the Lua core without standard libraries. Newlib may warn about unsupported POSIX file operations through nosys. The benchmark uses no POSIX file I/O. Preserve the Lua license with the build. Do not commit generated files.

### Workspace-only ARM tools on Debian 13 amd64

If the host build dependencies are installed but ARM GCC is missing, use Debian's signed trixie packages in a fresh sibling directory. This requires Bash, APT, dpkg-deb and the Debian archive keyring. Run once from the repository root. The two relative links supply the newlib paths normally configured during package installation.

```bash
(
    set -eu
    mkdir ../crankhub-arm
    cd ../crankhub-arm
    mkdir -p lists/partial cache
    echo 'deb [signed-by=/usr/share/keyrings/debian-archive-keyring.gpg] https://deb.debian.org/debian trixie main' > debian.list
    opts=(-o Dir::Etc::sourcelist="$PWD/debian.list" -o Dir::Etc::sourceparts=-
          -o Dir::State::lists="$PWD/lists" -o Dir::Cache="$PWD/cache" -o Acquire::Languages=none)
    apt-get "${opts[@]}" update
    apt-get "${opts[@]}" download gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-dev libnewlib-arm-none-eabi
    for pkg in *.deb; do dpkg-deb -x "$pkg" root; done
    cd root/usr/lib/arm-none-eabi
    ln -s ../../include/newlib include
    ln -s newlib lib
)
```

After successful extraction, run these commands in each new shell from the project root after SDK license acceptance. Use a fresh checkout or clean device outputs when switching compilers.

```bash
export PATH="$PWD/../crankhub-arm/root/usr/bin:$PATH"
source scripts/setup-linux.sh
arm-none-eabi-gcc --version
make -j2 package
arm-none-eabi-size device/build/pdex.elf
```

This selects current trixie packages. The tested versions were GCC 14.2.1, binutils 2.44 and newlib 4.5.0. The local ZIP includes build metadata and is for verification only.

## Three levels of testing

1. `make smoke` uses dlopen and mock SDK callbacks to exercise the packaged Linux module twice. It catches unresolved symbols, bad digests, missing results and lifecycle errors. Its clock is fake.
2. Run `"$PLAYDATE_SDK_PATH/bin/PlaydateSimulator" device/CrankHub.pdx` in a graphical session for a visual check. Simulator speed is host-dependent.
3. Run `make package` on Linux to test and create `build/CrankHub-0.16.0.zip` for the handheld. It includes the ARM binary, metadata, launcher art and Lua license.

## Hardware test

Use [CrankHub 0.16.0 build 18](https://github.com/billbong/CrankHub/releases/download/v0.16.0/CrankHub-0.16.0.zip). Upload the ZIP to [Sideload](https://play.date/account/sideload/) or extract it and copy CrankHub.pdx into Games in [Data Disk mode](https://help.play.date/games/sideloading/). Eject safely. Keep existing cartridges in place.

1. **Online** · Note the games already present. With Wi-Fi on, press **Up** in the library, select **GitHub** with **A** and grant access if prompted. Record the live catalog entries. Expect Skywire and Ricochet. Check that matching revisions show INSTALLED.
2. **Install** · Select Ricochet and press **A**. Expect the library to highlight it. If already installed, skip the download and record that separately. Launch it, then press **B** to return. Press **B** again to inspect storage and slots in Options.
3. **Offline** · Quit to Home, turn off Wi-Fi and reopen the hub. Launch Ricochet with the crank undocked. Leave the crank still and press **A** at each A LAUNCH prompt. After three misses, photograph SIGNAL LOST before retrying. Press **B** and launch a previously installed game if available.
4. **Optional interrupted download** · With an uninstalled game, press **B** while GETTING GAME is visible. Check that the previous games still open offline. If a transfer drops and RETRY appears, check the revision and press **A** to restart. Record whether the transfer completed too quickly to interrupt.
5. **Optional [LAN check](../docs/NETWORK.md)** · With Wi-Fi back on and a custom signed feed, cancel the publisher prompt with **B**. Reopen it and accept only if every fingerprint digit matches the offline signer. Omit private addresses from photos.

Send the result photo or first error with the step and source in private. A short report can use this format.

```text
Device revision / OS / build 18:
GitHub prompt / catalog / Ricochet downloaded or already installed:
Offline Ricochet / earlier game and result / optional LAN:
Ricochet score / AVG fps / LOW fps / MAX MS:
Optional benchmark ai_lua lua_peak_bytes / first error:
```

AVG measures active callback rate. LOW is the lowest rounded rate over completed windows of at least one active second. MAX MS is the longest callback gap. Build 8 exposes no total RAM or Ricochet memory reading on the device. For a separate memory sample, use the [runtime comparison](#optional-runtime-comparison) below and return the CSV privately. The `ai_lua` row's `lua_peak_bytes` covers only that benchmark's Lua allocations, excluding stacks, engine resources and allocator overhead.

For USB fallback after first launch and exit, copy trusted locally built .crank files unchanged into Data/com.bruu.crankhub/Cartridges/ using Data Disk. Eject safely before relaunching.

## Optional runtime comparison

Press **B** in the library, choose Benchmarks and press **A** to run all nine cases. Keep the device awake until the progress bar finishes. Expect three OK rows plus Motion 6/6 OK. Press A to switch between pages and B to return to the title. Record any crash or error.

Return `Data/com.bruu.crankhub/bench-0.16.0.csv` in Data Disk mode if requested. Each completed benchmark overwrites this version's CSV. Only the download menu uses networking. Normal gameplay does not write a report.

Pursuit displays p50/p99, Motion p50/p95, both in microseconds. The CSV has all nine cases including timer controls, synchronization and callback intervals. For timing boundaries and reference hashes see [BENCHMARK](../docs/BENCHMARK.md). Investigate any FAIL before interpreting speed.

Validate a capture with `python3 scripts/check-device.py /path/to/bench-0.16.0.csv`. The checker also accepts the 0.2 format. Mock data under build is only for checking the output format.
