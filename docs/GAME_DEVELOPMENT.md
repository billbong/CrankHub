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

Look in `build/local/relay/` for `relay-4.crank`, `Relay.pdx` and the test ZIP. Both hosts use the same cartridge bytes. Local PDX identities are for testing only. Use `make game GAME=skywire` for the registered showcase workflow. See [publication](DEVELOPMENT.md#publication) for distribution.

## Replay

```sh
make preview-local GAME=beacon STEPS='1:0:- 1:90:- 1:90:A 2:90:A 1:90:B'
make check-preview
```

Each of 1–8 steps specifies `ticks:degrees:buttons`. Hold 1–150 ticks at 0–359 degrees. Use `-` for no buttons or combine U, D, L, R and A without repeats. Reserve B for the last single tick. The printed directory contains Hub and standalone PBM frames and an event log. B returns to the library in the Hub and pauses the standalone game.

| Study | Run |
| --- | --- |
| [Raydash](../games/raydash/main.lua) · dashes, mine contact, charge exhaustion and six maps | `make check-raydash` |
| [Lantern](../games/lantern/main.lua) · scrolling, salvage, aiming across north and retry | `make check-lantern` |
| [Undertow](../games/undertow/main.lua) · mine and wall contacts, close calls and retry | `make check-undertow` |
| [Beacon](../games/beacon/main.lua) · crank and A under a fresh ID | `make check-local-game` |
| Vertical input, held directions and cancellation | `make check-local-dpad` |
| [Lockmere](../games/lockmere/main.lua) · unlock two gates and return with the pearl | `make check-lockmere` |
| [Relay](../games/relay/main.lua) · hold three targets and resume a stage | `make check-relay` |
| [Sungrid](../games/sungrid/main.lua) · five grids, two hosts, offline score | `make check-sungrid` |
| [Skywire](../games/skywire/main.lua) and [Ricochet](../games/ricochet/main.lua) · compare frames, sound and Lua state | `make qa-showcases` |
| [Blacktide](../games/blacktide/waves.lua) · statically linked C game with Lua wave rules | `make check-blacktide` |

## Relay

[Relay](../games/relay/main.lua) is a runtime 1 game in GitHub Downloads. AIM shows the target and NOW shows the current crank bearing. Hold the arc for 20 ticks, then press A for 100 points per station. An early tap keeps the hold. Leaving the arc clears it. Tune BUOY at 90° ±18°, SHIP at 225° ±12° and BASE at 0° ±7°. All edges count, including 353° and 7° across north.

Down at BUOY starts Drift. Each moving lock pays 150 plus five per centered tick up to 250. Up at BUOY jumps to the highest unlocked station with zero points. A dash marks a skipped station and a filled light marks a lock this run. The verified Hub installation remembers unlocks and the best score. Run `make check-relay` for both hosts and `make check-capacity` for installation and offline resume through the Hub.

## Lua API

The chunk receives an integer seed and returns two Lua functions. There are no standard libraries, file handles or network APIs. B and docking belong to the host.

- `update(angle, pressed, dx, dy)` runs at 50 fixed steps per second. Angle is clockwise from up, pressed is the A edge and axes range from −1 to 1. Return three integers. Outcome is 0 playing, 1 lost or 2 won. Sound is 0 silent, 1 fire, 2 sink, 3 repair, 4 burst, 5 hurt or 6 chime. Score is 0–999999.
- During update, `milestone()` reads the highest unlock and `milestone(n)` advances it. Both return the maximum so far, 0–4095. Give values stable meanings across revisions. Guard with `if milestone then ... end` for older Hubs. Persistence follows [save safety](ARCHITECTURE.md#save-safety).
- `draw()` receives a cleared screen once per frame. Use `line(x,y,x2,y2,white)`, `rect(x,y,w,h,white)`, `disc(x,y,r,white)`, `ring(x,y,r,white)`, `label(x,y,text,scale)`, `digits(x,y,value,width,scale)`, `arc(angle,halfWidth,radius,thickness)` and `stamp(x,y,scale)`. White is 1, black is 0. The stamp uses the cover. `polar(angle,radius)` returns x and y around screen center.

[Runtime limits](../src/cart.h) are 64 KiB of Lua allocations per cartridge state, a 25,000-instruction hook per initialization, update or draw and 300,000 estimated drawing work units per frame. These exclude native work and stack. Invalid results, budget overruns and script errors stop the game.

## Sprites and contacts

Declare at least `"runtime": 2` in game.json for sprites and contacts. Level 1 is the default for older games. The packer rejects direct calls to the new functions without the declaration. Authors must check indirect calls too. The provisional runtime marker is a leading Lua comment generated by the packer and counts toward the 16 KiB limit. This keeps format 1 usable on 0.19 and 0.20. The shared 0.18/0.19 catalog only offers level 1 games. See [catalog publication](DEVELOPMENT.md#catalog).

```lua
local spark = sprite(3, 5, ".#." .. "#X#" .. ".#.", "#.#" .. ".X." .. "#.#")
-- In draw()
blit(spark, 42, 10)
```

- During initialization, `sprite(width, ticks, frame, ...)` returns a handle for this session. Supply 1–8 equal, row-major strings. Use `#` for white, `X` for black and `.` for transparent. Each image is 1–16 pixels on each axis. Total construction is capped at 16,384 pixels, including repeated frames. The native rows use the tracked Lua heap.
- In draw, `blit(handle, x, y)` clips at the screen edges and layers later draws over earlier ones. Coordinates mark the top left. All instances follow the same session clock, starting at frame one and looping every frame count × ticks. Each frame lasts 1–255 simulation ticks. Pausing and repeated draws leave the frame unchanged. Each call costs 64 + 16 × height drawing units.
- In update, make at most 256 contact queries in total. `hitboxes(x,y,w,h, x2,y2,w2,h2)` returns true for at least one shared pixel. Adjacent rectangles are clear. Widths are 1–400 and heights 1–240. `hitcircles(x,y,r, x2,y2,r2)` takes centers and radii 0–200. Tangency counts as a hit. Both test geometry independently of sprite masks.
- Pass integer values, including x from −800 to 800 and y from −480 to 480. Use the integer results of `polar` for crank movement.

### Swept contacts

[Raydash](../games/raydash/main.lua) requires `"runtime": 3` and Hub 0.22 or newer. During update, `sweepcircle(x0,y0,x1,y1,r,cx,cy,cr)` tests a circle moving between two centres against a fixed circle. Endpoints, tangency and zero travel count. The same coordinate limits and shared 256-query budget apply. The test uses integer projection and squared cross products. It returns a boolean with no impact time or ordering.

Down before the first dash mirrors the maps and adds 100 per clear. Aim with the crank. A jumps up to 100 pixels along the dotted line. A mine anywhere on the line resets that map. Collect every star before running out of charge. Each star scores 100 points, plus 50 for each extra star in one dash and 50 for each unused charge on completion. Clearing maps one through five advances the milestone. Up before the first dash resumes the next unlocked map with zero points. Try `make preview-local GAME=raydash STEPS='1:270:A 44:90:- 1:90:A'` for a mine hit followed by a two-star chain.

### Undertow replay

Run `make check-undertow` with the SDK to build both outputs under `build/local/undertow/` and replay them. Install Undertow through GitHub in the Hub. Hold Down during the first approach for repeated mirrored laps at high speed after the first dive. In standard play, crank past 12 gates in Shelf, Rift and Abyss. The mines drift in Rift and the current speeds up in Abyss. Each gate is worth 100 points. Skim a live mine for 50 extra. A spends a pulse to clear the current mine. Two skims recharge it. Up at the start resumes the deepest unlocked area with zero points. A retries after a hit. B returns to the Hub or pauses active standalone play.

For the first gate, compare `make preview-local GAME=undertow STEPS='95:103:- 1:103:-'` with `make preview-local GAME=undertow STEPS='96:104:- 6:104:-'`. The first run hits a mine on tick 96. The second clears it by one pixel and awards 150 points on tick 102. Run `make -C crankbench undertow-budget` for six Linux host timings after warm-up, excluding the result overlay, SDK and display transfer.

## Scrolling maps

[Lantern](../games/lantern/main.lua) uses **runtime 4** (Hub 0.23 or newer) for maps and game memory. Set `"runtime": 4` in game.json for either feature.

- Initialize with `local map = tilemap(width, cells, sprite1, ...)`. A cell is 16 × 16 pixels. Supply 1–8 sprites and a single row-major string without separators. A dot leaves a cell empty. Letters A through H select the corresponding supplied sprites, anchored at the cell’s top left. Each axis is 1–128 cells, with at most 4,096 cells per map. Each cell consumes one unit of the shared 16,384 sprite pixel construction budget. Maps are immutable and keep their sprites alive.
- In update, `tileat(map, x, y)` uses world pixels and returns −1 outside the map, 0 for empty or the sprite index 1–8. Each call uses one of the 256 contact queries. The game decides which tiles block movement.
- In draw, `local ox, oy = viewport(map, x, y)` draws the visible tiles around the requested world center. The camera stops at map edges, anchoring smaller maps at zero. Subtract the returned origin when drawing actors. Screen labels need no adjustment. Both calls accept integer coordinates from −4096 through 4096. A viewport charges 320 work units per visible cell including partial and empty cells, at most 26 × 16 cells.

Try `make preview-local GAME=lantern STEPS='1:90:- 112:90:R 1:90:A 110:180:R 50:180:R 120:225:D'`. Follow the chart east around the breakwater to reach the lower channel. Towers award 300 points each and salvage adds 100 each. Run `make -C crankbench lantern-budget` for a six-pass Linux replay of the full 1,200-point route.

## Game memory

Call `saveformat(1)` once during initialization to opt in. Choose a format number from 1 through 65535. During update, `memory(index)` reads one of 64 signed 32-bit integers indexed from 1. `memory(index, value)` writes and returns the new value. Initial values are zero. Read restored data on the first update, check game-specific bounds and explicitly clear finished runs. Lantern uses words 1–4 for x, y, next tower and cargo bits.

Memory survives retries. Only a verified Hub installation persists these words across launches. In standalone or unverified USB play they are session-local. The Hub checkpoints changes on docking, a result or a clean exit. Updating words each tick does not write each tick.

Keep the number stable while the layout stays compatible. For an incompatible change, raise both the game revision and format number. The Hub backs up the previous checkpoint, by default clears the custom words and retains best score and milestone. Dropping the declaration or going backwards blocks saving. See [save safety](ARCHITECTURE.md#save-safety) and the [install and recovery replay](../tests/catalog/lantern.py).

### Controlled migration

For runtime 5 (Hub 0.24.0 or later), call `migrate(from, sourceIndex, min, max)` after `saveformat` during initialization. Declare up to 64 rules for one earlier format. Each rule copies one old word (1–64) to the next destination word, starting at 1. Bounds are inclusive signed 32-bit integers. Unmapped words start at zero.

The Hub verifies the old receipt and backup before conversion. Missing rules, a different source format or any value outside its range reset all custom words together. Score and milestone survive. Failed proof or backup blocks writing. Validate relationships between fields on the first update. See the [upgrade replay](../tests/catalog/lockmere.py) for a simulated older layout.

## Lockmere

[Lockmere](../games/lockmere/main.lua) stores x, y, area and seven flags for the key, two locks, pearl, two seals and crown. Walk northeast to K. Turn to 090° at the east lock and tap A. Use A at > to enter the vault. Open the southeast lock at 180°, collect P, then return through < and press A at W. Each + hides a seal activated with A. Collect both for 1,000 points on the regular route. Open G with both seals and cross the gallery for a 400-point crown. Contact with a guard returns you to the gallery door. Finishing clears the run and keeps the record.

Run `make check-lockmere` for standalone and Hub play. Run `make check-library` for installation and offline resumes at both crossings.

## Cartridge format 1

The format is provisional. The [packer](../scripts/cartridge.py) and [reader](../src/package.c) use a 64-byte little-endian header, 64-byte cover (most significant bit first), Lua text and a trailing CRC-32. Format 1 currently allows 16 KiB of Lua source and 16,516 bytes for the complete package. Revisit both limits as engine features and assets evolve. Measure real games and update the packer, reader, download buffers and boundary tests together. Keep the filename `<id>-<revision>.crank` consistent with the header. Give changed published packages a new revision.
