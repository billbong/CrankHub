# Roadmap

## Next

Bill put the GitHub catalog first. Sprites and collision are the next milestone.

1. **Sprites and collision.** Start with black-and-white sprites, transparency and animation. Support rectangle and circle collisions first. Defer pixel-perfect collision. Exercise the service with a playable crank-controlled example before expanding the API.
2. **Library grouping.** Decide with Bill how to expose earlier revisions and free space. Retain the ability to identify and remove exactly one version, cancel safely and reinstall with progress intact.

For the prototype, keep ownership and frequent operations in C. Expose bounded calls to Lua. Check clipping, overlapping sprites, animation timing, contacts at edges, teardown and replay parity. Measure cost before committing to a permanent API.

## Open work

| Area | Next useful evidence |
| --- | --- |
| Catalog | Page listings independently of installed games before the seventh listing. Keep 0.18 clients on a compatible feed. |
| Capacity | Bill favors 10–20 installed revisions. Prototype 20 under the existing 32 MiB cap. At 1 MiB each, 20 use 20 MiB. At 2 MiB each, 15 leave room for one more download. Measure actual assets, RAM and navigation before raising limits. |
| Installation | Interrupt between the evidence and package renames. Restart offline, launch the prior game and retry installation with the same save. |
| Authoring | Test Beacon’s second target and Relay’s final arc at 353° and 7° and just outside. Keep Relay local until publication is agreed. |
| Hardware, optional | Check power cycling, LAN, interrupted Wi-Fi and actual frame intervals. Capture three offline Ricochet runs on one device. Measure stack, heap, cold loading and repeated restarts separately. |
| Engine | Consider handles for assets, samples, particles, physics and group AI when games demonstrate a need. Prioritize reusable services over expanding Blacktide. |

## Decisions before release

The 1.0 scope is a proposal. Review library management, failed-update recovery, a reproducible two-output Lua example and supported API limits with Bill. No version or format freeze is approved.

Bill approved an unsigned development catalog on GitHub. Restore publisher signing before a final release or a production catalog service, whichever comes first. Agree with Bill on custody, backup, recovery, freshness, offline verification and migration of existing saves. A Docker service on Bill’s server is an option. No production deployment is approved.

Keep Mini3D integration, voice capture, streaming, the Codex companion and agent actions deferred. Multiplayer, accounts, public uploads and alternate language backends remain ideas.
