# Roadmap

## Next

**Connected areas.** Use the existing map and save APIs to cross between two areas, change an obstacle and return after an offline restart. Test both hosts, including camera bounds and a resume at each crossing. Measure peak allocation and active frame work in CrankBench before adding any new engine services.

## Open work

| Area | Next useful evidence |
| --- | --- |
| 0.23.2 hardware retest | Update in place on OS 3.1.2. Keep the data folder. Open Up → GitHub → A after a cold start and again after playing Raydash. Install Lantern or Relay and verify Raydash progress offline. If it restarts, record the last label, byte count and latest crashlog.txt entry. |
| Regression tests | Extend the generated 20-game coverage to replace remaining title-specific assumptions in installation and save tests. Keep gameplay replays for individual titles. |
| Catalog | Check stale GitHub responses after an upgrade removes a payload. Verify the HTTP 404 refresh hint against live cache delays. Revisit the catalog byte budget before adding more runtime levels. |
| Reinstallation | On hardware, remove the downloaded games, reinstall Skywire then Sungrid without restarting and check the offline record. Note any exact error and OS version. Check repeated score improvements across restarts for device-specific save rename failures. |
| Storage | Check whether repeated updates leave enough obsolete receipts to warrant a safe cleanup policy. Preserve proof for every installed game and all backups. |
| Authoring | Test Beacon’s second target after a turn. |
| Hardware, optional | Use the CrankBench diagnostics to measure frame intervals while scrolling Lantern and on the busiest Raydash map against the 50 FPS target and 30 FPS floor. Check power cycling, LAN and interrupted Wi-Fi. Capture three offline Ricochet runs on one device. Measure stack, heap, cold loading and repeated restarts separately. |
| Engine | Undertow and Raydash exercise sprites. Use a future action game to test moving targets and the order of multiple contacts before adding impact times to the swept-circle API. Defer pixel-perfect tests, samples, particles, physics and group AI until games demonstrate a need. |

## Decisions before release

The 1.0 scope is a proposal. Review library management, failed-update recovery, a reproducible two-output Lua example and supported API limits with Bill. No version or format freeze is approved.

Bill approved an unsigned development catalog on GitHub. Restore publisher signing before a final release or a production catalog service, whichever comes first. Agree with Bill on custody, backup, recovery, freshness, offline verification and migration of existing saves. A Docker service on Bill’s server is an option. No production deployment is approved.

Keep Mini3D integration, voice capture, streaming, the Codex companion and agent actions deferred. Multiplayer, accounts, public uploads and alternate language backends remain ideas.
