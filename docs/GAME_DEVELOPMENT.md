# Create a Lua game

Use reviewed local code. Start with the [host setup](DEVELOPMENT.md#setup) and run commands from the repository root.

## First cartridge

Run `make check-starter`. Open `build/starter-before.pbm` and `build/starter-after.pbm` to see the A-button test. Pick an unused ID such as `orbit` and create `games/orbit/` with three files.

| File | Requirements |
| --- | --- |
| [game.json](../games/starter/game.json) | Match the directory name. ID starts with a lowercase ASCII letter, then lowercase letters or digits, up to 15 characters. Revision 1–9999. Title 1–9 uppercase letters. Hint 1–17 uppercase letters, digits or spaces. |
| [cover.txt](../games/starter/cover.txt) | 32 columns × 16 rows of dots and hashes. |
| [main.lua](../games/starter/main.lua) | Self-contained Lua source up to 16,384 bytes. No bytecode or NULs. |

Example manifest and script

```json
{"id":"orbit","revision":1,"title":"ORBIT","hint":"A TO GROW"}
```

```lua
local radius, bearing = 6, 0
local function update(angle, pressed, dx, dy)
    bearing = angle
    if pressed then radius = 20 - radius end
    return 0, 0, 0
end
local function draw()
    local x, y = polar(bearing, 80)
    disc(x, y, radius, 1)
end
return update, draw
```

Copy the Starter cover, then run `make check-game GAME=orbit`. Startup is checked before replacing `build/orbit-1.crank`. For USB testing put the file in `Data/com.bruu.crankhub/Cartridges/` and reopen the Hub. USB alone supplies no verified save identity.

## Build both outputs

With the SDK configured, try a complete example.

```sh
make local-game GAME=relay
make check-relay
```

Look in `build/local/relay/` for `relay-2.crank`, `Relay.pdx` and the test ZIP. Both hosts use the same cartridge bytes. Local PDX identities are for testing only. Use `make game GAME=skywire` for the registered showcase workflow. See [publication](DEVELOPMENT.md#publication) for distribution.

## Replay

```sh
make preview-local GAME=beacon STEPS='1:0:- 1:90:- 1:90:A 2:90:A 1:90:B'
make check-preview
```

Each of 1–8 steps specifies `ticks:degrees:buttons`. Hold 1–150 ticks at 0–359 degrees. Use `-` for no buttons or combine U, D, L, R and A without repeats. Reserve B for the last single tick. The printed directory contains Hub and standalone PBM frames and an event log. B returns to the library in the Hub and pauses the standalone game.

| Study | Run |
| --- | --- |
| [Beacon](../games/beacon/main.lua) · crank and A under a fresh ID | `make check-local-game` |
| Vertical input, held directions and cancellation | `make check-local-dpad` |
| [Relay](../games/relay/main.lua) · hold three targets and resume a stage | `make check-relay` |
| [Sungrid](../games/sungrid/main.lua) · five grids, two hosts, offline score | `make check-sungrid` |
| [Skywire](../games/skywire/main.lua) and [Ricochet](../games/ricochet/main.lua) · compare frames, sound and Lua state | `make qa-showcases` |
| [Blacktide](../games/blacktide/waves.lua) · statically linked C game with Lua wave rules | `make check-blacktide` |

## Lua API

The chunk receives an integer seed and returns two Lua functions. There are no standard libraries, file handles or network APIs. B and docking belong to the host.

- `update(angle, pressed, dx, dy)` runs at 50 fixed steps per second. Angle is clockwise from up, pressed is the A edge and axes range from −1 to 1. Return three integers. Outcome is 0 playing, 1 lost or 2 won. Sound is 0 silent, 1 fire, 2 sink, 3 repair, 4 burst, 5 hurt or 6 chime. Score is 0–999999.
- During update, `milestone()` reads the highest unlock and `milestone(n)` advances it. Both return the maximum so far, 0–4095. Give values stable meanings across revisions. Guard with `if milestone then ... end` for older Hubs. Persistence follows [save safety](ARCHITECTURE.md#save-safety).
- `draw()` receives a cleared screen once per frame. Use `line(x,y,x2,y2,white)`, `rect(x,y,w,h,white)`, `disc(x,y,r,white)`, `ring(x,y,r,white)`, `label(x,y,text,scale)`, `digits(x,y,value,width,scale)`, `arc(angle,halfWidth,radius,thickness)` and `stamp(x,y,scale)`. White is 1, black is 0. The stamp uses the cover. `polar(angle,radius)` returns x and y around screen center.

[Runtime limits](../src/cart.h) are 64 KiB of Lua allocations per cartridge state, a 25,000-instruction hook per initialization, update or draw and 300,000 estimated drawing work units per frame. These exclude native work and stack. Invalid results, budget overruns and script errors stop the game.

## Cartridge format 1

The format is provisional. The [packer](../scripts/cartridge.py) and [reader](../src/package.c) use a 64-byte little-endian header, 64-byte cover (most significant bit first), Lua text and a trailing CRC-32. Format 1 currently allows 16 KiB of Lua source and 16,516 bytes for the complete package. Revisit both limits as engine features and assets evolve. Measure real games and update the packer, reader, download buffers and boundary tests together. Keep the filename `<id>-<revision>.crank` consistent with the header. Give changed published packages a new revision.
