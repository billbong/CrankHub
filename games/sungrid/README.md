# Sungrid

Restore power to five solar arrays. A bright sun is on. A hollow circle is off. Light all nine cells to advance.

- Turn the crank 40 degrees per cell to scan in reading order. The D-pad moves one cell per press and wraps within rows or columns.
- Press A to flip the selected lamp and its immediate horizontal and vertical neighbors. Pulses stop at the edge.
- The bars on the right show remaining pulses. Running out resets the current grid and keeps earlier points. Dock to pause in the Hub. B returns to the library.
- A shortest solution earns 100 points per grid. Each extra pulse costs 10. Resetting a grid reduces its starting value to 60. A perfect run scores 500. Press A after victory to play again.

Each layout starts fully lit and applies a reversible sequence of switches. The first grid teaches the center cross. Later grids require overlapping pulses.

## Play in CrankHub 0.17.0

Press Up in the library, select GitHub, choose Sungrid and press A. After installation, press A on the cabinet to play. The game works offline and retains the best score.

## Local builds

Run `make check-sungrid` from the repository root with the [SDK toolchain](../../device/README.md). For a [USB test](../../docs/CARTRIDGES.md), use `build/local/sungrid/sungrid-1.crank`. The standalone test build stays local. A USB copy without publisher evidence has no persistent Hub record.
