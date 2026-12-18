# CrankHub interface

**Owner direction** · Make CrankHub feel like a small, playful operating system inside one Playdate application. Give the crank a visible purpose and each game its own personality. The interaction below is a first design proposal.

## First playable idea · a mechanical arcade

A miniature monochrome arcade fills the 400 × 240 display. Each installed game has its own cabinet. Turning the crank moves the row past a fixed viewing window. Turn slowly to inspect one cabinet at a time or spin to travel across the collection. A short click marks each stop. The D-pad works with the crank docked.

The selected cabinet comes alive. Blacktide's lighthouse sweeps the water while a tentacle curls around the marquee. A second game gets a different silhouette and animation. Press A and the cabinet screen expands into the game. Returning to the library brings the player back to the same cabinet. Make the transition interruptible so an experienced player can launch immediately.

## Interaction and performance

- Start in the offline library. Keep installed games playable while the catalog is unavailable. Leave room for a download desk and settings as later destinations.
- Show a legible title and launch hint at rest. Use silhouettes, white space and outlines to keep the selection readable on the physical display. Support quiet, reduced-motion navigation.
- Preview only the selected game with bounded artwork or a short animation. Browsing never executes game scripts. Use a static cover when no preview is available.
- Release preview resources before allocating the active game. Preserve the selected game ID and restore it on exit. Measure scrolling, launch latency and memory across repeated switches.
- Prototype with two local games first. Test crank and D-pad selection, immediate launch, return to the same selection and recovery from a failed launch. No catalog or 3D dependency is needed for this test.
