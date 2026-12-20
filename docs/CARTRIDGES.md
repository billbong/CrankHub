# CrankHub cartridges · experimental format 1

CrankHub reads trusted local games from `Data/com.bruu.crankhub/Cartridges/`. This is a prototype. The owner has not frozen the format or public API. The [hardware test](../device/README.md#hardware-test) explains installation.

## First Lua cartridge

Use a C compiler, Make, Python 3 and Lua 5.4 development files (pkg-config name `lua5.4`, or set `LUA_CFLAGS` and `LUA_LIBS`). No Playdate SDK is required. From the repository root run:

```sh
make check-starter
```

This packs the [local template](../games/starter/main.lua) as `build/starter-1.crank`, runs the ordinary startup check and tests its rendered response in the host engine. Open `build/starter-before.pbm` and `build/starter-after.pbm` in a PBM viewer. A moves the square from left to right, release holds it there and the next press moves it back. The test checks both positions on every step. It runs after the startup check has installed the local package.

To start a project, choose an unused folder and ID. For example, with `games/firstgame` absent:

```sh
cp -R games/starter games/firstgame
```

Replace `games/firstgame/game.json` with:

```json
{"id":"firstgame","revision":1,"title":"FIRST","hint":"A TO SWITCH"}
```

```sh
make check-game GAME=firstgame
./build/test-hub --starter build/firstgame-1.crank
```

The second command checks the original square movement and writes the same two previews. Once you change the mechanics, keep using `make check-game` for startup and adapt the input assertions to your game. Edit the on-screen title in `main.lua` separately from the cabinet title. See the [Lua API](#lifecycle-and-lua-api) below. The original [starter fixture](GAME_BUILDS.md#starter-direct-test) also has an optional direct build. With SDK setup, try `make local-game GAME=firstgame` for a copied project under the [local Lua restrictions](GAME_BUILDS.md#local-lua-projects).

## Build a package

Use Python 3 from the repository root.

```sh
python3 scripts/cartridge.py games/skywire
make cartridges
make test
```

The first command writes `build/skywire-1.crank`. The Make target builds all three samples. No Playdate SDK is needed for packing. Use [Skywire](../games/skywire/main.lua) as a small complete project. Its Lua and cover are both external to the PDX. [Moonrush](../games/moonrush/main.lua) supplies different rules to the common Moonshift source. The build tool concatenates trusted local project sources, so the resulting file is self-contained.

Each trusted project supplies `game.json`, `main.lua` and a 32 × 16 monochrome `cover.txt` using dots and hashes. The optional shared path is read on the build host only. The package name is derived from the ID and positive integer revision. Keep distinct revisions as separate files while testing. Remove a superseded revision only after the new one works. Each revision has its own cabinet. Only verified official downloads qualify for persistent records and unlocks.

## Check startup before replacing a package

With the host C compiler and Lua 5.4 configured, run `make check-game GAME=skywire` from the repository root. Substitute a trusted directory name under `games/`. This executes local Lua code. The host checks the staged file with the C package reader, starts a session with seed 7, draws once, advances 20 ms with neutral input, draws again and closes the session. A failed check leaves the previous output untouched. Success replaces the package in `build/` and prints package size and peak host Lua allocation in bytes.

This is a startup check only. Later inputs, full gameplay, device memory and timing need separate tests. The plain Python packer still works without compiling the host.

## Byte layout

All multibyte integers are little-endian. Text fields are ASCII, terminated and padded with zero bytes.

| Offset | Bytes | Contents |
| --- | ---: | --- |
| 0 | 4 | ASCII CRK and format byte 1 |
| 4 | 2 | Lua API level 1, flags 0 |
| 6 | 2 | Lua text length from 1 to 16,384 |
| 8 | 4 | Revision from 1 to 9,999 |
| 12 | 16 | ID starting with a lowercase ASCII letter, then lowercase letters or digits |
| 28 | 10 | Cabinet title, uppercase letters |
| 38 | 18 | Play hint, uppercase letters, digits and spaces |
| 56 | 8 | Reserved zeros |
| 64 | 64 | 32 × 16 pixels, four bytes per row, most significant bit first |
| 128 | variable | Lua source text |
| end minus 4 | 4 | CRC-32 of all previous bytes |

The [reader](../src/package.c) checks exact length, ID and revision against the filename, metadata, API and CRC. CRC detects accidental damage. Anyone can recompute it. **Only copy trusted code.** USB has no publisher check. The [download menu](NETWORK.md) separately verifies the publisher and package digest during installation.

## Lifecycle and Lua API

The [device](../device/main.c) collects up to six matching filenames on startup, sorts them and validates each file. Keep at most six packages in this directory. The menu shows USB CHECK for skipped entries. Browsing uses static metadata and the stamp without starting Lua. On launch the file is read and checked again. A missing, changed or invalid game is refused. B returns to the library. A shared 22,026-byte buffer holds the game across retries. The local reader checks up to 16,517 bytes to detect overflow.

The Lua chunk receives an integer seed and returns two Lua functions. The API has no Lua standard libraries, filesystem or networking handles. There is no bytecode or native code loader.

- `update(angle, pressed, dx, dy)` runs at 50 fixed steps per second. Angle is clockwise from up, pressed is the A edge, and each D-pad axis ranges from −1 to 1. Return three integers for outcome (0 playing, 1 lost, 2 won), sound cue (0–6), and score (0–999999). B and docking belong to the hub.
- During `update`, call `milestone()` for the highest unlock (initially 0) or `milestone(n)` to advance it. Both return the maximum so far. Use integers 0–4095 with stable meanings across revisions. Lower values have no effect. Calls outside update or invalid arguments stop the game. Guard with `if milestone then ... end` for older Hubs.
- The Hub loads before the first update and saves improvements with the record at round end or clean exit. File access stays in the Hub. Without approved evidence the value is session-local. Games decide what an unlock enables. A milestone cannot store a changing inventory, position or arbitrary Lua state.
- `draw()` receives a cleared 400 × 240 monochrome canvas. Use `line(x,y,x2,y2,white)`, `rect(x,y,w,h,white)`, `disc(x,y,r,white)`, `ring(x,y,r,white)`, `label(x,y,text,scale)`, `digits(x,y,value,width,scale)`, `arc(angle,halfWidth,radius,thickness)` and `stamp(x,y,scale)`. White is 1, black is 0. The stamp uses the cartridge's artwork. `polar(angle,radius)` returns a position around the screen center.
- [Runtime limits](../src/cart.c) are 64 KiB of Lua allocator requests per state, a count hook at 25,000 Lua instructions for initialization and each update or draw call, and 300,000 estimated drawing work units per frame. The hook is not a wall-clock deadline. Native work, parser cost, stack and allocator overhead are separate. Protected call failures exit to the hub. No arbitrary third-party code should be accepted.

## Catalogs

Run `make catalog` to stage the three packages and catalog.json in build/catalog for developer tools. The JSON is unsigned. The Playdate uses a separate [signed feed](NETWORK.md) derived from identical packages. Keep [standalone and hub payloads](GAME_BUILDS.md) aligned.
