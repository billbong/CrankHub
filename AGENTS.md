# Working on CrankHub

## Start here

1. Read this file, [STATUS](docs/STATUS.md) and [ROADMAP](docs/ROADMAP.md). Check `git status -sb` and `git log -3 --oneline`. Preserve concurrent work.
2. Follow Bill’s current request. For autonomous work pick the first unblocked task in STATUS. Complete one coherent, testable package. Respect session limits and stop after the handoff.
3. Follow the relevant guide only. Run `make help` for commands.

| Need | Read |
| --- | --- |
| Product direction or trade-offs | [Vision](docs/VISION.md) |
| Runtime, storage, downloads or save safety | [Architecture](docs/ARCHITECTURE.md) |
| Setup, checks, publishing or optional hardware | [Development](docs/DEVELOPMENT.md) |
| Lua API, examples or cartridge format | [Game development](docs/GAME_DEVELOPMENT.md) |
| Performance comparisons | [Benchmark skill](.agents/skills/crankhub-benchmark/SKILL.md) |

## Development after the cleanup

Start each feature milestone with a concrete player action and a way to test it. Build a playable example early. Move reusable operations into the engine as the game needs them. Prioritize infrastructure when it removes a demonstrated blocker, protects player data or fixes a reproducible failure.

At handoff, check the result against the [vision](docs/VISION.md). Record the outcome and next step in STATUS. Put actionable gaps in ROADMAP and remove resolved items.

## Decisions and communication

- Write code and repository documentation in English. Report to Bill in German. Include outcomes, evidence, limitations and the next step. Routine reports need no questions.
- After a release ask one to three strategic questions in German, each with a short recommendation. Check settled decisions first. After 30 minutes without a response, resolve delegated reversible choices from the roadmap. Silence never approves critical action or starts another package before reset.
- Handle implementation, sequencing, tests and reversible blockers independently. Ask before costs, destructive actions, major architecture changes, freezing formats, external deployment, publisher custody or declaring 1.0.
- Preserve the native C engine and embedded Lua model. No downloaded native code or .pdz Data experiments. Keep Pip local. No automatic downloads. Never commit credentials, SDKs or generated binaries outside the [publication policy](docs/DEVELOPMENT.md#publication).

## Finish

- Test through the user entry point. Run `make test` and `make sanitize` after code changes, plus `make smoke` after platform changes. Add targeted checks from the development guide. Report exact gaps. Hardware observations are optional. Never infer device speed from host tests.
- Run `git diff --cached --check` and inspect the staged diff. Push verified work promptly. Publish finished runnable Hub milestones per [publication policy](docs/DEVELOPMENT.md#publication).
- Keep one home per fact. Keep the handoff short. Link to existing details. Keep logs, old plans and release history in Git and Releases. Add a Markdown file only for a distinct ongoing need. Run `make check-docs`.
