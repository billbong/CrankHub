# Priorities after CrankHub 0.8.0

1. **Hardware** · Verify the independent catalog on build 9 and check [offline relaunch](../device/README.md#hardware-test) with an existing installation. LAN and interrupted transfers remain separate checks. Record AVG, LOW and MAX MS for three offline Ricochet runs on one device and build. Keep the [synthetic host report](BENCHMARK.md#ricochet-host-frame-budget) separate.
2. **Host** · Keep `make check-offline` as the two-install, fresh-process regression for Ricochet and Moonrush. Choose a [save identity](ARCHITECTURE.md#open-question-for-cartridge-saves), then test isolation and retention with two games before implementing persistence.
3. **Builds** · Keep the [Ricochet return and miss checks](GAME_BUILDS.md#experimental-ricochet-startup) in showcase QA. Verify offline play and sound alongside CrankHub on hardware. Gate each [standalone download](GAME_BUILDS.md#local-standalone-candidates) on its own tested candidate ZIP and device result. Only Skywire and Ricochet are in scope.
4. **Authoring** · Add a reusable input preview for [local Lua projects](GAME_BUILDS.md#local-lua-projects) beyond the fixed Starter and Beacon replays. Keep the [vertical replay](GAME_BUILDS.md#vertical-input-check) in local QA. Check the second Beacon target after a turn. [Relay](GAME_BUILDS.md#relay) covers a full three-lock round and retry in both hosts. Next check its final arc at 353° and 7° and just outside both edges.

Central hosting and production key custody require owner approval. See [STATUS](STATUS.md) for reproduction.
