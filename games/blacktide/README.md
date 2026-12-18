# Blacktide

Survive the night at the lighthouse. Three 20-second waves lead to a kraken that fires rings of projectiles and speeds up below half health. This is the first playable reference game for [CrankHub](../../docs/VISION.md). It debuted in CrankBench 0.4.0 and now runs in [CrankHub](../../docs/HUB.md).

## At sea

- **A** starts a run. Undock the crank when ready. Move with the D-pad, including diagonals. Aim with the crank. The cannon fires automatically. Crank straight up aims north, a clockwise quarter turn aims east when viewed from the right.
- Keep moving to dodge the chargers and the hollow shots from ranged enemies. A dotted guide shows where the cannon points. The squares at the top left track hull strength.
- Chain kills for up to 8× points. Taking damage breaks the chain. Eight kills outside a pulse trigger a shock wave that clears enemy shots and damages nearby enemies.
- Between waves tap **Left** or **Right** to refit. Each break repairs one hull point up to six. Choose spread or faster fire, then faster fire or double damage, then full repairs or faster fire.
- Dock the crank to pause. Undock to resume. **B** returns to the hub at any time. **A** retries from the result screen. Scores last one run.

## Performance check

Photograph the result screen after playing on hardware. AVG FPS uses the number of active callback intervals divided by their elapsed time. LOW FPS is the lowest rounded rate across consecutive non-overlapping windows of at least one active second. MAX MS is the largest interval, including single-frame stalls. Docked time, the system menu and refit screens are excluded. This measures callback cadence, not panel scanout. Look for an average close to 50, investigate lows below 30 or intervals above 33 ms. Averages can hide stutters.

## Implementation

[Wave rules](waves.lua) run once per group in an embedded Lua state. The trusted script receives wave number, tick within the wave and spawn event index. It returns enemy kind, count, delay in ticks and spacing in degrees. Its text is bundled at build time. The current game still depends on game-specific C code and requires a new build to change. Future cartridges need reusable engine calls, a validated loader and resource budgets.

[Simulation](../../src/tide.c) uses a fixed 20 ms step, 64 enemy slots, 100 shots and 80 particles. [Rendering](../../src/tide_draw.c) writes a clipped 400 × 240 monochrome framebuffer. [Device code](../../device/main.c) samples input and plays synth cues. The [session](../../src/session.c) processes up to four steps per callback and releases the Lua state on exit. The device frees the synth. A retry replaces the Lua state and reuses the synth. No online services or score uploads.

Run `make test` from the project root. `./build/test-tide --frames` also writes PBM snapshots under build. These direct host renders have no device clock, so their FPS readouts are zero. `make smoke` checks the packaged module with simulated input, a known 25 FPS clock and an interrupted run.
