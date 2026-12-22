# Roadmap

## Next

1. **Library grouping.** Decide with Bill how to expose earlier revisions and free space. Prototype a cabinet per game with a revision picker in Details. Retain the ability to identify and remove exactly one version, cancel safely and reinstall with progress intact.
2. **Runtime compatibility.** Before publishing games that require new bindings, keep older clients on a compatible feed. Test a new game and an upgrade on a Hub without the required API. Preserve the previous playable build and save. Keep Undertow local.

## Open work

| Area | Next useful evidence |
| --- | --- |
| Regression tests | Use small generated games for catalog, installation and save tests. Verify that releasing a new game revision leaves unrelated tests unchanged. Keep gameplay replays for individual titles. |
| Catalog | Page listings independently of installed games before the seventh listing. Preserve the 0.18 feed. |
| Capacity | Bill approved 20 local installation slots under the existing 32 MiB cap. Version 0.19 supports six. Count each installed revision separately and check peak storage during updates. Test navigation and memory with all 20 slots occupied. |
| Installation | Interrupt between the evidence and package renames. Restart offline, launch the prior game and retry installation with the same save. |
| Authoring | Test Beacon’s second target and Relay’s final arc at 353° and 7° and just outside. Keep Relay local until publication is agreed. |
| Hardware, optional | Measure frame intervals in the busiest scene of a sprite-heavy game against the 50 FPS target and 30 FPS floor. Check power cycling, LAN and interrupted Wi-Fi. Capture three offline Ricochet runs on one device. Measure stack, heap, cold loading and repeated restarts separately. |
| Engine | Try the provisional sprite API in a second game before stabilizing it. Measure source size, heap, dense scenes and missed contacts during rapid movement. Defer pixel-perfect tests, samples, particles, physics and group AI until games demonstrate a need. |

## Decisions before release

The 1.0 scope is a proposal. Review library management, failed-update recovery, a reproducible two-output Lua example and supported API limits with Bill. No version or format freeze is approved.

Bill approved an unsigned development catalog on GitHub. Restore publisher signing before a final release or a production catalog service, whichever comes first. Agree with Bill on custody, backup, recovery, freshness, offline verification and migration of existing saves. A Docker service on Bill’s server is an option. No production deployment is approved.

Keep Mini3D integration, voice capture, streaming, the Codex companion and agent actions deferred. Multiplayer, accounts, public uploads and alternate language backends remain ideas.
