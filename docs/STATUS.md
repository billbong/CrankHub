# Handoff

**Hub** · [CrankHub 0.19.0, build 21](https://github.com/billbong/CrankHub/releases/tag/v0.19.0). The [development catalog](https://github.com/billbong/CrankHub/tree/catalog/feed) offers Skywire, Ricochet and Sungrid. Development builds need no signing key.

**Playable prototype** · [Undertow](GAME_DEVELOPMENT.md#sprites-and-contacts) exercises provisional native sprites and contacts. Keep it local. It requires the new bindings. The same cartridge produced 683 matching gameplay frames across both SDK modules, excluding navigation text. The 103° hit, 104° skim, wall hit, retries and 600-point finish matched.

**Limits** · Keep format 1 for now. Undertow uses 3,469 source bytes and 3,601 package bytes. On Linux x86-64 with GCC 14.2 `-O2` and Lua 5.4.8, six runs of `make undertow-budget` peaked at 17,242 Lua bytes and 41,960 drawing units. Median per-run p95 was 14.7 µs across 491 active frames per run. These host results cannot establish device FPS.

## Next task

Plan [library grouping](ROADMAP.md#next) with Bill. Recommended default is one cabinet per game, latest installed revision first, with individual versions and their sizes under Details. Keep total storage in Options. Test removal, cancellation, offline launch and reinstall with the same record. If the UI choice is pending, start with the listed regression fixtures.

**Verified on Linux** · SDK 3.1.2 passed `make test sanitize`, `make -j2 package` (includes smoke), `make check-undertow`, `make check-library` and `make docker-test`. Replayed the live Sungrid files through mock SDK networking and reopened offline. Physical Playdate results remain optional and open.
