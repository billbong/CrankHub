# Moonshift

Turn the crank to move the arc around the moon. Catch 24 incoming stars in three increasingly fast sets. You have three hull points. The dotted path predicts where a star will reach the orbit. Centering the catch earns ten extra points and consecutive catches multiply the base score up to eight times.

Press **A** to widen the shield for 0.9 seconds. It recharges in 4.5 seconds, indicated by the boost meter. Dock to pause, undock to resume. After winning or losing, press **A** to retry. **B** returns to the library at any time.

## First Lua game

[main.lua](main.lua) holds all game rules and drawing instructions. The build embeds its source as a byte array. A fresh state receives a seed and returns two functions. The current [private bindings](../../src/cart.c) are a prototype.

- `update(angle, pressed)` runs at 50 fixed steps per second and returns an outcome, sound cue and score. A button edges reach only one tick.
- `draw()` runs once per displayed frame. The native renderer provides lines, rectangles, discs, rings, labels, digits and two centered polar helpers. Drawing occurs directly in the monochrome framebuffer.
- [Session](../../src/session.c) owns the clock, pause behavior, result overlay and retry. The library never executes previews as Lua.

Moonshift remains built in. Its [Moonrush variant](../moonrush/main.lua) uses the [USB package loader](../../docs/CARTRIDGES.md). Use trusted projects only. There is no persistent progress or network access. The current API is intentionally provisional. Measure CPU, allocation and timing on hardware before expanding it.

Run `make test` for two deterministic Moonshift replays. The perfect run scores 1,880 and the missed-catch replay loses on star three. Run `./build/test-hub --frames` to capture host renderings in build.
