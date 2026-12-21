# Playdate releases

Push verified code promptly. Publish every finished runnable Hub milestone as a versioned GitHub Release with its sideload ZIP. Publish standalone game ZIPs in `pdx-releases/` without game tags or GitHub Releases. Record optional Playdate checks separately as completed or pending. Missing device evidence never blocks pushes, downloads or releases. Fix known blocking defects and failed automated checks before distributing affected builds. Account uploads remain separate.

For Hub distribution record the ARM build, full `make test` including download fixtures, `make smoke`, workflow checks and ZIP verification below. For games follow the [package checklist](GAME_BUILDS.md#before-publishing-each-game). Documentation alone needs no release.

## Prepare

1. Keep the product identity stable. The author is `Bill B.` and the bundle ID follows `com.bruu.<gamename>`. CrankBench uses `com.bruu.crankbench`. From 0.5.0 build 6, CrankHub uses `com.bruu.crankhub` and continues the release sequence. Version 0.2.1, build 3, is the first benchmark with the new ID. Data from the earlier test ID is separate.
2. Run `python3 scripts/release.py patch` once for a new build. Use `minor` or `major` for larger milestones. These reset lower components according to SemVer. The decimal build number increases by exactly one across every version transition. Keep the change to device/Source/pdxinfo in the release commit.
3. Refresh current links, examples and status. Follow [device setup](../device/README.md), then run `make test`, `make sanitize` and `make package`. Check the packaged metadata. Historical measurements keep their original versions.

## Publish and verify

The release workflow targets main on changes to device/Source/pdxinfo. It checks the previous metadata revision, compiles for ARM, tests the Linux module, checks ZIP contents and publishes a vMAJOR.MINOR.PATCH tag at the tested commit. The publishing step downloads the GitHub asset and checks byte equality. A manual run on main is available for recovery before publication. Inspect a failed run and existing tags before retrying. Never overwrite an existing published version.

For a manual release from an authenticated GitHub CLI checkout with full history, run `python3 scripts/release.py check` after committing, rebuild from a clean checkout, then run `python3 scripts/release.py publish` from that exact pushed commit. Confirm the release is public and the named asset is downloadable before announcing success.

## Local development samples

Attach only the Hub sideload ZIP. Keep .crank files and catalog.json local. The device obtains games through the build-pinned [development snapshot](NETWORK.md) on the catalog branch. Verify its active entries separately. Restore signing before final release or dynamic hosting. No private signing credentials are needed during development. CI runs make docker-test during packaging and tears down its loopback server.

## Delivery format

Attach CrankHub-MAJOR.MINOR.PATCH.zip with one CrankHub.pdx directory at the root containing pdxinfo, pdex.bin, LUA-LICENSE.txt and the compiled launcher files card.pdi, icon.pdi and launchImage.pdi under launcher/. Exclude simulator modules, hidden files, debug artifacts and SDK content. Update the explicit allowlist and tests when adding any assets.

For [account upload](https://play.date/account/sideload/) select the release ZIP as downloaded. For [USB installation](https://help.play.date/games/sideloading/) extract it and copy the PDX directory. GitHub-generated source archives do not contain a device build.
