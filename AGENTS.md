# CrankHub contributor guide

## Resume a session

1. Read [STATUS](docs/STATUS.md) for the active task, evidence and blockers. Check `git status --short --branch` and `git log -3 --oneline` before editing. Preserve concurrent changes.
2. Read [ROADMAP](docs/ROADMAP.md) and the relevant [architecture decisions](docs/ARCHITECTURE.md). Use [the benchmark skill](.agents/skills/crankhub-benchmark/SKILL.md) for measurement work.
3. Pick the first unblocked task in STATUS unless the user gives a different priority. A device is only required for hardware conclusions. Keep improving the host tests when hardware is unavailable.

## Decision ownership

The owner delegates routine implementation, sequencing, testing and internal tooling. Ask before consequential commitments such as selecting the final runtime or language, freezing the cartridge format or enabling an external distribution service. Bring measurements, alternatives and a recommendation. Continue independent work while awaiting a decision. Coordinate hardware requests around a versioned ZIP with a short test and one clear way to return evidence.

## Release policy

The owner authorizes a GitHub Release for every finished runnable phase or version. Follow [RELEASING](docs/RELEASING.md). Use author `Bill B.` and stable `com.bruu.<gamename>` identity. CrankBench is `com.bruu.crankbench`. Increment buildNumber by one and advance MAJOR.MINOR.PATCH by at least a patch for each new build distributed to users. Verify the downloadable ZIP and link it directly. Keep generated assets outside Git. Upload to a personal Playdate account remains a separate user action.

## Working conventions

- Use English for code and repository documentation. Answer the project owner in German when they write in German.
- Keep shared simulation in `src/`, platform glue in `device/`, validation in `tests/`. Avoid SDK dependencies in the host build. Use explicit units on timing and memory fields.
- Keep benchmark workloads deterministic. Validate the reference independently when changing a golden value. Explain workload changes and version the results. Keep timings out of pass/fail criteria on shared hosts.
- Use bounded storage in frame loops. Measure before optimizing. Document allocation lifetime and teardown when adding a resource. Do not mix the SDK Lua state with embedded Lua.
- Only trusted, built-in programs are accepted today. No remote execution or arbitrary filesystem access. See the architecture for future cartridge requirements.
- Keep SDKs, toolchains, credentials, generated binaries and local paths out of Git. The repository is public. Do not redistribute Panic's SDK.
- Run `make test` and `make sanitize` after code changes. Run `make smoke` after platform changes when the SDK is available. If a check cannot run, record the exact gap. Use `git diff --check` and inspect the staged diff.
- Update STATUS at handoff with completed work, exact commands, remaining uncertainties and a concrete next step. Keep design rationale in ARCHITECTURE and results in BENCHMARK. Never promote host timings to Playdate measurements.
