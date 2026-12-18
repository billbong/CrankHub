# USB cartridges · experimental format 1

CrankHub 0.6.0 reads trusted local games from `Data/com.bruu.crankhub/Cartridges/`. This is a prototype. The owner has not frozen the format or public API. The [hardware test](../device/README.md#hardware-test) explains installation.

## Build a package

Use Python 3 from the repository root.

```sh
python3 scripts/cartridge.py games/skywire
make cartridges
make test
```

The first command writes `build/skywire-1.crank`. The Make target builds both samples. No Playdate SDK is needed for packing. Use [Skywire](../games/skywire/main.lua) as a small complete project. Its Lua and cover are both external to the PDX. [Moonrush](../games/moonrush/main.lua) supplies different rules to the common Moonshift source. The build tool concatenates trusted local project sources, so the resulting file is self-contained.

Each trusted project supplies `game.json`, `main.lua` and a 32 × 16 monochrome `cover.txt` using dots and hashes. The optional shared path is read on the build host only. The package name is derived from the ID and positive integer revision. Keep distinct revisions as separate files while testing. Remove a superseded revision only after the new one works. Each revision has its own cabinet. No automatic rollback or save migration yet.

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

The [reader](../src/package.c) checks exact length, ID and revision against the filename, metadata, API and CRC. CRC detects accidental damage. Anyone can recompute it. **Only copy trusted code.** There is no signature check or general security sandbox. No automatic network delivery is enabled.

## Lifecycle and Lua API

The [device](../device/main.c) collects up to six matching filenames on startup, sorts them and validates each file. Keep at most six packages in this directory. The menu shows USB CHECK for skipped entries. Browsing uses static metadata and the stamp without starting Lua. On launch the file is read and checked again. A missing, changed or invalid game is refused. B returns to the library. One 16,517-byte buffer holds a package across retries, including a byte to detect overflow.

The Lua chunk receives an integer seed and returns two Lua functions. The API has no Lua standard libraries, filesystem or networking handles. There is no bytecode or native code loader.

- `update(angle, pressed, dx, dy)` runs at 50 fixed steps per second. Angle is clockwise from up, pressed is the A edge, and each D-pad axis ranges from −1 to 1. Return three integers for outcome (0 playing, 1 lost, 2 won), sound cue (0–6), and score (0–999999). B and docking belong to the hub.
- `draw()` receives a cleared 400 × 240 monochrome canvas. Use `line(x,y,x2,y2,white)`, `rect(x,y,w,h,white)`, `disc(x,y,r,white)`, `ring(x,y,r,white)`, `label(x,y,text,scale)`, `digits(x,y,value,width,scale)`, `arc(angle,halfWidth,radius,thickness)` and `stamp(x,y,scale)`. White is 1, black is 0. The stamp uses the cartridge's artwork. `polar(angle,radius)` returns a position around the screen center.
- [Runtime limits](../src/cart.c) are 64 KiB of Lua allocator requests per state, a count hook at 25,000 Lua instructions for initialization and each update or draw call, and 300,000 estimated drawing work units per frame. The hook is not a wall-clock deadline. Native work, parser cost, stack and allocator overhead are separate. Protected call failures exit to the hub. No arbitrary third-party code should be accepted.

## Self-hosted development catalog

Run `make catalog` to stage `build/catalog/` with the two packages and `catalog.json`. Each entry includes a relative filename, revision, API, title, size and SHA-256. A server can serve these three files side by side as static files. No credentials, uploads or server processes are involved in this command. A hash from an unsigned index cannot establish a trusted publisher.

The owner wants one self-hosted origin for early development, followed later by one central CrankHub catalog. The current build does not fetch this index. Before internet delivery, agree on the origin and trust model, authenticate a manifest, validate staged downloads and prove recovery from interruption and full storage. Keep the [standalone and hub payloads](GAME_BUILDS.md) aligned.
