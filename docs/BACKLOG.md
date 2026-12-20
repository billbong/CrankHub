# Priorities after CrankHub 0.8.0

1. **Optional hardware** · Verify the independent catalog on build 9 and check [offline relaunch](../device/README.md#hardware-test) after a physical power cycle. LAN and interrupted transfers remain separate checks. Record AVG, LOW and MAX MS for three offline Ricochet runs on one device and build. Measure stack and heap peaks separately from the [isolated ARM links](BENCHMARK.md#isolated-arm-pursuit-sizes) reported by `make -s backend-sizes`. Keep the [synthetic host report](BENCHMARK.md#ricochet-host-frame-budget) separate.
2. **Host** · Keep `make check-offline` as the two-install, fresh-process regression for Ricochet and Moonrush. Choose a [save identity](ARCHITECTURE.md#open-question-for-cartridge-saves), then test isolation and retention with two games before implementing persistence.
3. **Builds** · Keep the [Ricochet return and miss checks](GAME_BUILDS.md#experimental-ricochet-startup) in showcase QA. Keep [published ZIPs](../pdx-releases/) versioned and verify downloads. Standalone hardware checks are optional.
4. **Authoring** · Keep `make check-preview` for the [two-host preview](GAME_BUILDS.md#local-input-preview) of trusted Lua projects. Keep the [vertical replay](GAME_BUILDS.md#vertical-input-check) in local QA. Check the second Beacon target after a turn. [Relay](GAME_BUILDS.md#relay) covers a full three-lock round and retry in both hosts. Next check its final arc at 353° and 7° and just outside both edges.

Central hosting and production key custody require owner approval. See [STATUS](STATUS.md) for reproduction.
