# CrankHub contributor guide

## Resume a session

1. Read [VISION](docs/VISION.md) first. Preserve the one-install offline hub goal, native C engine with Lua games, and 50 FPS target with a 30 FPS floor. Read [STATUS](docs/STATUS.md) for the active task, evidence and blockers. Check `git status --short --branch` and `git log -3 --oneline` before editing. Preserve concurrent changes.
2. Read [ROADMAP](docs/ROADMAP.md) and the relevant [architecture decisions](docs/ARCHITECTURE.md). Use [the benchmark skill](.agents/skills/crankhub-benchmark/SKILL.md) for measurement work.
3. Pick the first unblocked task in STATUS unless the user gives a different priority. A device is only required for hardware conclusions. Keep improving the host tests when hardware is unavailable.

## Owner communication

After each release ask Bill one to three strategic questions in German, each with a short recommendation. Routine reports and test submissions need no question. Ask briefly in German only for a genuine strategic decision or required approval. Lead with the result and include a recommendation and practical trade-off when helpful.

Focus on decisions that shape the product, such as which games to prioritize, the authoring experience, compatibility, performance targets or who can publish. Check the latest conversation and docs/STATUS.md for answers first. Avoid repeating settled questions, asking the owner to choose routine implementation details or making independent work wait for optional input. Record accepted decisions and remaining open choices in the relevant project documents. After 30 minutes without a reply, decide delegated reversible questions using the roadmap. Silence never approves a critical decision or starts a follow-up package before the next reset.

## Decision ownership

The owner delegates routine implementation, sequencing, testing and internal tooling. Ask before consequential commitments such as changing the approved C/Lua architecture, freezing the cartridge format or enabling an external distribution service. Bring measurements, alternatives and a recommendation. Continue independent work while awaiting a decision. Coordinate hardware requests around a versioned ZIP with a short test and one clear way to return evidence.

## Release policy

Push verified code promptly. Publish every finished runnable Hub milestone as a versioned GitHub Release with its sideload ZIP. Publish standalone game ZIPs in `pdx-releases/` without game tags or GitHub Releases. Record optional Playdate checks separately as completed or pending. Missing device evidence never blocks pushes, downloads or releases. Fix known blocking defects and failed automated checks before distributing affected builds. Follow [RELEASING](docs/RELEASING.md). Use author `Bill B.` and stable `com.bruu.<gamename>` identity. CrankHub is `com.bruu.crankhub`. Earlier CrankBench builds used `com.bruu.crankbench`. Increment buildNumber by one and advance MAJOR.MINOR.PATCH by at least a patch for each new build distributed to users. Verify the downloadable ZIP and link it directly. Keep build outputs outside Git except published standalone ZIPs and the versioned text feed. Upload to a personal Playdate account remains a separate user action.

## Working conventions

- Use English for code and repository documentation. Answer the project owner in German when they write in German.
- Keep shared simulation in `src/`, platform glue in `device/`, validation in `tests/`. Avoid SDK dependencies in the host build. Use explicit units on timing and memory fields.
- Keep benchmark workloads deterministic. Validate the reference independently when changing a golden value. Explain workload changes and version the results. Keep timings out of pass/fail criteria on shared hosts.
- Design for the [playful hub](docs/HUB.md) and [one-command game builds](docs/GAME_BUILDS.md). Keep game logic independent of the launcher. Expose reusable native operations through a common versioned Lua API for both targets. Distinguish plans from working commands.
- Use bounded storage in frame loops. Measure before optimizing. Document allocation lifetime and teardown when adding a resource. Do not mix the SDK Lua state with embedded Lua.
- Future apps are in scope long term. The voice companion is deferred by the owner. Keep Pip local.
- Only the Hub may fetch [catalogs](docs/NETWORK.md) on explicit request. During development use immutable SHA-512 snapshots from GitHub and the private Docker mirror. No key generation or signing step. Preserve earlier endpoints, evidence and save identities. Reinstate publisher signing before a final release or dynamic hosting, whichever comes first. Agree on custody and hosting with Bill first. Keep USB inputs trusted. Avoid automatic updates or deployment of a persistent service without owner approval. Do not freeze the format.
- Keep SDKs, toolchains, credentials, other generated binaries and local paths out of Git. The repository is public. Do not redistribute Panic's SDK.
- Run `make test` and `make sanitize` after code changes. Run `make smoke` after platform changes when the SDK is available. If a check cannot run, record the exact gap. Use `git diff --check` and inspect the staged diff.
- Update STATUS at handoff with completed work, exact commands, remaining uncertainties and a concrete next step. Keep design rationale in ARCHITECTURE and results in BENCHMARK. Never promote host timings to Playdate measurements.
