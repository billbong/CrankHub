# Priorities after CrankHub 0.8.0

1. **Hardware** · Verify the independent catalog on build 9 and check [offline relaunch](../device/README.md#hardware-test) with an existing installation. LAN and interrupted transfers remain separate checks.
2. **Host** · Choose a [save identity](ARCHITECTURE.md#open-question-for-cartridge-saves), then test isolation and retention with two games before implementing persistence.
3. **Builds** · Verify both [standalone test ZIPs](GAME_BUILDS.md#local-builds) coexist with CrankHub and launch offline on device. Compare [Moonrush](GAME_BUILDS.md#experimental-moonrush-startup) timing across its first speed change in both hosts. Compare the first [Ricochet](GAME_BUILDS.md#experimental-ricochet-startup) paddle bounce after a brick hit in both hosts, including ball direction and remaining lives. Check audible output on hardware when a device build is ready.

Central hosting and production key custody require owner approval. See [STATUS](STATUS.md) for reproduction.
