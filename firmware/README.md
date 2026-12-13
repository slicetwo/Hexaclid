# Firmware

These files go on top of the upstream tree at https://github.com/pichenettes/eurorack (see `UPSTREAM_BASE.txt` for the exact commit).

## Build

1. Clone upstream and check out the base commit named in `UPSTREAM_BASE.txt`.
2. Copy this folder's `marbles/` and `build_notes/` over the upstream tree.
3. Run the PC tests: `make -f marbles/euclid/test/makefile`. Every suite must print PASSED.
4. Build: `make -f marbles/makefile wav` (needs the ARM toolchain the upstream project uses).
5. Check that `build/marbles/marbles.bin` and `build/marbles/marbles.wav` are freshly built before flashing.

`build_notes/` holds the staged patches and the linker and compiler notes from development.
