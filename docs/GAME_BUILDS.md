# One game project, two outputs

**Owner decision** · One build command must produce both a CrankHub game package and a standalone Lua/C Playdate game from the same project. The fixed `make game` command supports Skywire, Ricochet, Moonrush and the opt-in Starter fixture.

## Local builds

After [Linux setup](../device/README.md#linux-x86-64-build) with the SDK, Lua sources, ARM GCC and newlib, run a command from the repository root.

| Command | Hub cartridge | Standalone PDX directory |
| --- | --- | --- |
| `make game GAME=moonrush` | `build/games/moonrush/moonrush-1.crank` | `build/games/moonrush/Moonrush.pdx` |
| `make game GAME=skywire` | `build/games/skywire/skywire-1.crank` | `build/games/skywire/Skywire.pdx` |
| `make game GAME=ricochet` | `build/games/ricochet/ricochet-1.crank` | `build/games/ricochet/Ricochet.pdx` |

The [builder](../scripts/game.py) prepares a single payload from the game project and embeds it in the [standalone host](../standalone/main.c). It checks the bytes in the ARM ELF and Linux module, the packaged ARM header and the PDX metadata before replacing the selected game's generated directory. Keep personal files outside these directories. A failed compile leaves the previous pair in place. Run `make qa-showcases` separately for gameplay checks.

Each command also writes a device test ZIP beside the cartridge. Run `make game-zips` to build Skywire and Ricochet only, check the ZIPs and deliberately rebuild each with an empty SDK directory. Both games are staged before either output directory changes. A build failure in either project preserves both previous sets. A failed directory rename triggers rollback. This does not guarantee recovery after a power loss or forced shutdown. The missing-SDK test verifies that all retained files keep their SHA-256 hashes. The archives are `build/games/skywire/Skywire-Test.zip` and `build/games/ricochet/Ricochet-Test.zip`. Each contains one test-named PDX directory with pdex.bin, pdxinfo and the Lua license. Keep the cartridge and Linux module outside the archive.

Optional device check: use [Playdate Sideload](https://play.date/account/sideload/) with each intact ZIP. Verify both Test entries coexist with CrankHub. Start each offline, test crank and A, then check B pauses and resumes.

Local metadata uses the title plus Test, author Bill B., `invalid.example.crankhub.<game>.test`, version `0.0.<revision>` and the cartridge revision as build number. Keep these test identities separate from distribution. Confirm release identities and independent version histories before shipping. No tag or release is created.

## Local Lua projects

After Linux SDK setup, try the [Beacon example](../games/beacon/main.lua). It uses the crank to point a receiver at a signal. Press A when aligned to score and move the target.

```sh
make local-game GAME=beacon
make check-local-game
```

The first command writes `build/local/beacon/beacon-1.crank`, `build/local/beacon/Beacon.pdx` and `build/local/beacon/Beacon-Test.zip`. Its test ID is `invalid.example.local.beacon.test`. It runs the host startup check before installing the output set. Keep only generated files there. When changing the title, move the previous output directory aside first.

For your own trusted project, create `games/<id>/` with [game.json, cover.txt and main.lua](CARTRIDGES.md#first-lua-cartridge). Match the directory name to the manifest ID. Run `make local-game GAME=<id>` with your ID substituted. No central registration is needed. Use regular files and self-contained Lua. Keep project and local output directories free of symlinks. This command executes your Lua on the host. Use only your own or reviewed trusted projects. The local mode rejects shared source references and ignores project C headers. The hint supplies pause help. The local direct build sends crank angle, A and both D-pad axes during play. Up gives dy = −1, Down gives +1 and neither or both give 0. The hub filters held navigation buttons at launch until release. The standalone has no library transition. B controls pause and help. Reserve the bottom-right 52 × 9 pixels at (348,229) for the pause hint. Full API parity, native C projects and distribution are outside this experiment.

The second command copies Beacon under a fresh ID, invokes the same build and checks the exact cartridge inside the decompressed ARM payload (SDK 3.1.2). A Linux mock then tests a miss at 0°, a lock at 90°, the rendered score, sound call and pause hint. The test then changes the target rotation from 137° to 113°, requires a different cartridge and ARM binary, and checks the updated payload and replay again. Finally it replaces the temporary Lua with an invalid return value. Startup must fail and the entire previous output set must remain byte-identical. This fixture checks the first lock and does not exercise the second target, vertical D-pad input or physical hardware. The temporary copy and its generated outputs are removed. Neither command changes the standard batches or release candidates.

### Local input preview

Use the Linux SDK setup above with your own reviewed, self-contained Lua project. The preview runs local code. It uses the same temporary dual build as local-game and leaves previous game outputs alone.

```sh
make preview-local GAME=beacon STEPS='1:0:- 1:90:- 1:90:A 2:90:A 1:90:B'
make check-preview
```

Supply 1–8 space-separated `ticks:degrees:buttons` steps. Hold each angle (integer 0–359 clockwise from up) and button set for 1–150 synthetic 20 ms ticks. Use `-` to release, or combine U D L R A once each. A triggers on the press edge. B is allowed only alone for one final tick. In play it exits to the hub library or pauses the direct game. Direct result screens can show help instead.

The last line gives a fresh `build/preview-<id>-…` directory. Each step ends with two 400 × 240 monochrome PBM images, for example `hub-0003.pbm` and `direct-0003.pbm`. Numbers count cumulative ticks after launch. `events.txt` records the input, synth call count and last frequency per step (zero for silence). No audio recording or device timing is involved.

The check copies Beacon under a fresh ID and title. It compares gameplay above the direct footer, checks a turn and a lock, and keeps the final B screens separate. Other games can have different prompts and overlays. The preview does not require their frames to match.

### Relay

[Relay](../games/relay/main.lua) keeps Beacon's teaching example separate. Turn the crank to the bright arc for BUOY, SHIP and BASE. Hold inside the arc for 20 simulation ticks until all five bars fill and A LOCK appears. Tap A for 100 points. An early tap inside the arc shows TOO SOON, then TAP A AGAIN when the bars fill. The first tap earns no points and does not cancel the hold. Leaving the arc clears the current hold. After three locks press A on ALL CLEAR to retry.

Relay revision 2 unlocks SHIP after BUOY and BASE after SHIP. From BUOY press Up to skip to the highest unlocked station without scoring skipped locks. The local example can retain unlocks on retry. For persistent progress run `make check-save-update` with the isolated signed fixtures. Relay is outside the public feed.

Run `make local-game GAME=relay` for `build/local/relay/relay-2.crank`, `Relay.pdx` and `Relay-Test.zip` in the same directory. Run `make check-relay` to rebuild and replay both Linux modules. The test checks both early-tap messages, a direct B pause at tick 19, interrupted hold, 90°, 225° and 356° (inside the final arc across north), sound calls, 300 points and a new lock after retry. The ARM image is built but only the Linux modules execute. Relay stays outside standard batches and release candidates.

## Vertical input check

Run `make check-local-dpad` with the same SDK setup. A temporary project draws the digit dy + 1. The Linux SDK mock loads the cartridge through the hub library and the same payload through the direct module without file access. It checks 0, 0, 2, 1, 1 for Up, held Up, Down, release and simultaneous Up/Down. B must return to the hub library and allow relaunch. In direct mode B pauses and resumes, then Down must work again. The test checks the embedded ARM bytes but executes the Linux builds. Simultaneous buttons are synthetic. Only `make local-game` enables the new axis in the direct host. Fixed fixtures keep their prior controls.

## Starter direct test

The [starter tutorial](CARTRIDGES.md#first-lua-cartridge) runs without an SDK. With the Linux SDK and ARM tools above, run these commands from the root to retain both outputs and test the exact Linux module:

```sh
make check-starter
make game GAME=starter
make -o download-test smoke
cmp build/starter-1.crank build/games/starter/starter-1.crank
./build/module --starter build/games/starter/Starter.pdx/pdex.so
```

For a temporary build, `python3 tests/direct/check.py starter` runs the full hub smoke prerequisite, then checks cartridge equality and both input paths. The [shared check](../tests/starter.h) samples the square at both ends of the track. A moves it right, release leaves it there and another press returns it left. The direct module runs without a file API. Its B pause footer is outside the checked area.

The fixed Starter replay targets `games/starter` only. Its [controls header](../games/starter/controls.h) supplies the direct host's help text and footer bounds. The Lua payload is unchanged. The local Starter-Test.zip uses `invalid.example.crankhub.starter.test`. Starter is excluded from the standard cartridge batch, showcase QA, ARM size baseline, game-zips and candidate list. This does not enable arbitrary Lua or C projects.

## Local standalone candidates

Skywire and Ricochet 0.1.0 build 1 are public in [pdx-releases](../pdx-releases/). Device checks remain open. Moonrush is outside this distribution.

Run from a clean checkout with the same SDK 3.1.2 and ARM GCC 14.2.1 setup as above. Published identities follow the repository naming convention. Both use Bill B. as author.

| Command | Bundle ID | Local ZIP |
| --- | --- | --- |
| `make game-candidate GAME=skywire` | `com.bruu.skywire` | `build/candidates/skywire/0.1.0-1/Skywire-0.1.0-1.zip` |
| `make game-candidate GAME=ricochet` | `com.bruu.ricochet` | `build/candidates/ricochet/0.1.0-1/Ricochet-0.1.0-1.zip` |

The [candidate builder](../scripts/game_candidate.py) prints the commit and ZIP SHA-256. It pins SDK buildtime to the commit time and fixes ZIP timestamps. The adjacent PDX and cartridge are local checks only. Existing candidate directories block overwrites. Reproduce in another clean checkout at the same commit with the same tools. Each game starts at 0.1.0 build 1 independently. Advance its SemVer and increment its build number by one for each subsequent distribution. Test installations keep their own IDs. Installing a candidate does not update them or migrate saves.

### Compare the first candidates

Keep the delivered archives outside the rebuild directory. In a separate clean checkout of `9a33c52406f000e1d8f036c92bf83230f8195c18`, run both candidate commands above. From the branch containing the comparison script, run the following with the original files and that checkout's output directory.

```sh
python3 tests/compare_candidates.py /path/to/Skywire-Test.zip /path/to/Ricochet-Test.zip /path/to/checkout/build/candidates
```

The script pins the delivered SHA-256 values and prints the candidate hashes. Expected candidate ZIP SHA-256 at that commit (later commits change buildtime):

- Skywire `03d611d725e701450cbca58569e3708be79c469c14bcaad37b2b56d909393683`
- Ricochet `23bbb1d625435daa839c8674f610d2c37d0fc0ab54785d6dc6af234c3c876924`

Within each PDX, pdex.bin and LUA-LICENSE.txt matched byte for byte. The decompressed ARM images contained the checked revision 1 cartridges (Skywire 3359 bytes, Ricochet 2575). The PDX folder dropped `-Test`. In pdxinfo, the title dropped ` Test`, the test IDs changed to the proposed IDs above, version advanced from 0.0.1 to 0.1.0 and buildtime changed from 850976566 (Skywire) or 850976571 (Ricochet) to 850998234. Author, buildNumber and pdxversion stayed unchanged. ZIP timestamps also differ. A Test installation cannot verify installation under the new identity.

### Before publishing each game

1. Pin the source commit. Run `make check-game GAME=<id>` and the ARM candidate build above for each supported game. Verify one top-level PDX, ARM payload, author, bundle ID, version, build number and ZIP integrity.
2. Add the versioned ZIP to [pdx-releases](../pdx-releases/) with its download link, source commit and SHA-256. Preserve previous versions. Use no game tag, GitHub Release or Hub release helper.
3. Download the public ZIP and compare SHA-256. Record optional device observations separately (offline launch, crank, A, B pause/resume, sound and relaunch). Pending hardware checks never delay publication.

## Experimental Moonrush startup

`make game GAME=moonrush` uses the Moonrush variant and the shared Moonshift Lua source. Its optional Moonrush-Test.zip stays outside the two-game batch. Run `make check-game GAME=moonrush`, `make -o download-test smoke` and `./build/module --moonrush build/games/moonrush/Moonrush.pdx/pdex.so` for a local check. The direct host uses the original footer row at y=220 for B PAUSE.

The Linux mock runs both cases from the hub library and from the direct PDX with file access disabled. Seed 1000 places the first star at 61°. At 101° the ship misses at tick 58 unless A activates boost at tick 20. Check zero versus ten points, the chain, note calls and the second star.

After the boosted catch, steer up to four degrees per update toward 305°, 8°, 226° and 69°. Both hosts must register catches on ticks 58, 127, 196, 265 and 327. Each catch animation takes eleven ticks. The fifth star therefore travels for 51 ticks instead of 58. The test checks the score before and after each catch, the note and the HUD transition to the next star. Star five brings the total to 270. These are synthetic 20 ms steps. Full direct gameplay and device performance remain unverified.

## Experimental Ricochet startup

After [Linux setup](../device/README.md#linux-x86-64-build), run `python3 tests/direct/check.py ricochet` for Ricochet alone or `make qa-showcases` for both direct builds and all three cartridge startups. The [QA runner](../tests/direct/check.py) runs hub smoke tests once and checks each selected revision-one cartridge with the host engine. It embeds those same bytes into a temporary ARM and Linux PDX, checks the payload in both ELF files and verifies the ARM package header. Each game supplies its own footer layout and help text. The builder deletes the temporary PDX after testing and leaves the cartridge in build/.

The Linux mock launches Ricochet from the packaged hub library, then repeats the trace in the direct module with file access disabled. Both hosts must show the title, launch prompt, zero score and their own B hint. The test checks the full 66-pixel paddle edge against the same expected positions on 108 callbacks per host before serving. Turning from 350° to 10° and back moves the center from 200 to 227 and back. Further clockwise turns clamp it at 360. Holding left moves five pixels per tick down to 40. Holding right returns it to 200, where it stays on release.

A serves the ball on tick 1. On tick 36, the display must show 100 points. The test checks the serve and brick synth calls (784 and 587 Hz) and teardown. Full replay parity remains specific to Skywire. Both fixtures use test-only identities and make no device timing claims.

The shared read-only Lua probe repeats the serve in temporary Linux builds of both hosts. As in the Ricochet budget replay, hold Right on ticks 37–65. At tick 73 the ball reaches x=346 over the paddle centered at 345. Vertical velocity changes from +3 to −3 and y moves from 202 to 204 then 201 with 100 points and three lives. Leave the paddle at 200 instead and the ball passes it, costs one life on tick 84 and returns to the launch prompt on tick 85 with 100 points. Both hosts must independently match these values.

## Experimental Skywire replay

After [Linux setup](../device/README.md#linux-x86-64-build) with the Playdate SDK and ARM toolchain, run this opt-in check from the repository root.

```sh
python3 tests/skywire/check.py
```

The [fixture](../tests/skywire/check.py) runs `make smoke` and `make check-game GAME=skywire`, then embeds the checked revision 1 cartridge in a temporary PDX under `build/`. It verifies the payload in the direct ARM ELF and Linux module, checks the packaged ARM header and runs both Linux modules with mock SDK callbacks. Expect `601 matching frames with verified prompts, 7 matching playNote calls` for the current trace. The initial frame and 600 updates use the same seed, clock, crank and A-button sequence. The test removes its temporary directory and leaves the normal hub and cartridge build outputs in place. It creates no release ZIP and publishes nothing.

The direct host creates a triangle synth at launch and frees it on exit. The mock checks waveform selection, immediate playback, frequency, volume and duration for each frame, including frames without notes. It excludes the library navigation sound. Audible output and physical device performance remain unverified.

A second replay builds temporary Linux modules with a read-only [Lua probe](../tests/direct/state.c). It compares 14 named numeric variables captured by the update function at launch and after each step. A at frame 9 must raise boost from 0 to 36 and recharge from 0 to 210. Both count down on frame 10. The first gate must register at frame 102. Missing fields fail the test. This checks selected game state on one trace, excluding the random generator, boolean flags and full VM state. The packaged modules and ARM builds contain no probe.

The instrumented replay continues at 0 degrees without buttons from frames 601 through 1200. Hull drops from one to zero at tick 787. All 14 fields including the final score must remain frozen until retry. Check the distinct B labels (Hub or Help) on the result screen. Press A at frame 1201 (25,020 ms). No cartridge file reopens. All sampled fields return to launch values except the gate center, which changes from 108 to 73 with the new clock seed. Hold 90 degrees and press A on the 90th step after retry. At step 102 both hosts must pass the first gate with three hull points and a score of 20. After gate one, follow the fixed [crank targets](../tests/module.c) at one degree per step until each target is reached. The route uses no feedback from the probe. Gate crossings occur when x first reaches 84 or less, with speed increasing every six gates. At retry tick 1916 both hosts must show ALL CLEAR, 002710 and their respective retry prompts, with all three hull points intact. Streak points total 1,860 (20 through 120, then twelve more awards of 120). Seventeen center bonuses add 850. The test checks the 1047 Hz synth call on entry and stable results on the next callback. The 3,119 state snapshots include launch. Full image and audio comparisons cover the original 601 frames.

During direct play, B pauses and resumes. Docking the crank suspends play independently. On the result screen B toggles control help and A retries. The fixture replaces the Skywire-specific footer and shared hub prompts in its own display code. The replay checks the original B HUB label at launch and renders B PAUSE into the expected 48 × 7 pixel footer region before comparing every byte. The subsequent controls check covers pause, docking, loss, help, retry and a fresh shield cue. In the hub B still returns to the library.

## Blacktide native development PDX

After Linux SDK setup run `make check-blacktide`. The last line gives the local `build/blacktide-<unique>/Blacktide.pdx` directory (test ID `invalid.example.crankhub.blacktide.test`). Each run keeps a fresh output after verification. No distribution ZIP is created.

The hub already links Blacktide into its executable. This prototype compiles the same C movement, combat and renderer with embedded Lua wave instructions from `games/blacktide/waves.lua`. The standalone entry calls `session_start` with BLACKTIDE and seed 1000 instead of opening a package. The D-pad moves the ship, the crank aims and docking pauses. Left and right press edges select refits. A retries after a run. B has no hub to return to and is unused.

The builder checks test metadata, the ARM package header and linked gameplay symbols. The Linux SDK mock starts Blacktide via A in the normal hub at 1000 ms and directly in the prototype without file access. Both runs use seed 1000. Turn three degrees per 20 ms update and hold right, up, left and down for 40 ticks each in a repeating square. At tick 1000 the framebuffer must show PICK A REFIT. Release movement and press right after 200 ms to select Rapid Fire. The HUD must advance from wave 1 to 2. The mock checks the first three 174 Hz firing calls in each wave at ticks 1, 7, 13 before the upgrade and 1, 6, 11 after it. The replay compares all 1022 frames including launch, then checks docking pauses each game. It does not execute the ARM image or verify physical audio.

## Future support for other games

```sh
make game GAME=blacktide
```

This future dual build would require a portable Lua game. Neither `make game` nor `make local-game` packages native Blacktide. The development PDX above produces no .crank file and adds no native loader.

| Output | Contains | How it starts |
| --- | --- | --- |
| CrankHub cartridge | Manifest, Lua game logic and prepared assets | The installed hub checks compatibility and opens it from the library |
| Standalone PDX | The same game payload, a direct entry point, native C engine and embedded Lua | Launches the game from the Playdate home screen without CrankHub or a network connection |

Produce an upload-ready ZIP wrapping the standalone PDX as part of the same command. Keep the hub cartridge outside that ZIP. Building locally must not publish either artifact.

## Shared build path

1. Read one project definition with a stable game ID, title, version, build number, required API capabilities, Lua entry point and asset list. Validate it once. Prepare one game payload and compute its digest.
2. Emit the [cartridge](CARTRIDGES.md) for a compatible hub. Game-specific native binaries cannot be shipped inside it. If a required C operation is missing, report the missing capability before claiming success for both targets.
3. Link a minimal standalone host with the required native modules. Embed the validated payload. Use the same Lua bindings, clock, resource limits and session lifecycle. Omit the library, catalog and updater. Let each host handle exit and storage.
4. Derive the standalone metadata from the game project. Use `Bill B.` and a stable `com.bruu.<gamename>` identity distinct from CrankHub. Both outputs describe the same game revision. Advance SemVer and build number once per released game revision, independently of the hub version. Apply the [sideload checks](RELEASING.md) to the standalone ZIP.
5. Stage both results before reporting success. A broken standalone build must not leave a stale ZIP paired with a fresh cartridge. Keep game saves scoped to each installation. Any cross-installation migration needs an explicit design.

## Acceptance checks

- From a clean checkout, build both targets with one invocation and no game source edits. Verify identical Lua and asset digests and matching game revision.
- Replay the same input trace and random seed in each host. Compare game state and rendered game frames. Exclude host menus and transitions.
- Launch standalone offline on a device without the hub. Launch the same revision from the hub, exit to the library and start another game. Measure frame cadence, peak memory and teardown on both paths.
- Change a rule and an asset, rebuild once and verify both outputs reflect the change. The installed hub binary must remain unchanged for compatible games.

Blacktide 0.4.0 still implements most of its gameplay in C. Move game decisions into Lua and expose reusable C operations before calling it a portable cartridge. The two-output promise applies to games targeting the shared API.
