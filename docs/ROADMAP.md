# Roadmap

## Next

**Next original game.** Pick a contrasting genre and reuse a proven capability from the arcade updates. Deliver through the catalog, test offline return and check the interval between new titles against the [delivery goal](VISION.md#a-growing-playdate-arcade). Use what slowed delivery to guide the next engine investment.

## Library upgrades

Review difficulty and first-minute feedback with players. Prioritize improvements that change how the second run plays. Check score saturation, extended sessions and legibility on device. Keep the [quality standard](VISION.md#what-makes-a-game-worth-keeping) for every game.

**Lockmere adventure.** Give players a reason to return to the well after their first expedition. Keep this a catalog update on runtime 5 if feasible.

- Turn the well into a crossroads. Add a route through at least two new areas, a choice between a guarded shortcut and a puzzle path, and a permanent change visible on return.
- Let players use the crank to alter the route while avoiding a clearly signaled patrol. Teach the interaction safely before combining it with danger. Restart at a safe crossing after contact. Finish with a challenge that combines both skills and a distinct ending.
- Give each area recognizable scenery, sound cues and a clear destination. Make secrets optional. If capacity is tight, trim decoration and extra encounters first.
- Prove it from Downloads on a fresh install and an upgrade from revision 1 with a saved run. Finish both routes, test edge-of-camera contacts, quit mid-route, resume offline and verify the changed world and record. Test both hosts. Check the busiest route in CrankBench and verify the published download.

**Growing library.** Help returning players find new games and resume favorites. Before publishing title 21 in the catalog, prove that the Hub can browse beyond 20 entries while keeping 20 local slots and preserving older clients and installed games. If the reported device restart recurs, prioritize recovery and a regression test.

## Open work

| Area | Next useful evidence |
| --- | --- |
| 0.26.0 hardware retest | Update in place on OS 3.1.2. Keep the data folder. Open Up → GitHub → A after a cold start and again after playing Raydash. Install one game, then use Right → A in the same list. Stop with B, resume and verify Raydash progress offline. If it restarts, record the last label, byte count and latest crashlog.txt entry. |
| Regression tests | Extend the generated 20-game coverage to replace remaining title-specific assumptions in installation and save tests. Keep gameplay replays for individual titles. |
| Catalog | Verify the tested HTTP 404 refresh hint against actual GitHub cache delays after a payload changes. Revisit the catalog byte budget before adding more runtime levels. |
| Reinstallation | On hardware, remove the downloaded games, reinstall Skywire then Sungrid without restarting and check the offline record. Note any exact error and OS version. Check repeated score improvements across restarts for device-specific save rename failures. |
| Storage | Check whether repeated updates leave enough obsolete receipts to warrant a safe cleanup policy. Preserve proof for every installed game and all backups. |
| Hardware, optional | Use the CrankBench diagnostics to measure frame intervals while scrolling Lockmere and Lantern and on the busiest Raydash map against the 50 FPS target and 30 FPS floor. Check power cycling, LAN and interrupted Wi-Fi. Capture three offline Ricochet runs on one device. Measure stack, heap, cold loading and repeated restarts separately. |
| Engine | Undertow and Raydash exercise sprites. Use a future action game to test moving targets and the order of multiple contacts before adding impact times to the swept-circle API. Defer pixel-perfect tests, samples, particles, physics and group AI until games demonstrate a need. |

## Decisions before release

The 1.0 scope is a proposal. Review library management, failed-update recovery, a reproducible two-output Lua example and supported API limits with Bill. No version or format freeze is approved.

Bill approved an unsigned development catalog on GitHub. Restore publisher signing before a final release or a production catalog service, whichever comes first. Agree with Bill on custody, backup, recovery, freshness, offline verification and migration of existing saves. A Docker service on Bill’s server is an option. No production deployment is approved.

Keep Mini3D integration, voice capture, streaming, the Codex companion and agent actions deferred. Multiplayer, accounts, public uploads and alternate language backends remain ideas.
