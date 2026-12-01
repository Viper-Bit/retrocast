# Atari 7800

The Atari 7800 part of [retrocast](../../README.md): `retrocast` plays a
cartridge, `atari7800_headless` runs one without a window, and
`atari7800recomp` recompiles one (through `-DROMS`, see the
[root README](../../README.md#recompiling-a-game)).

## Status
- **Cartridges**: up to 48 KB, SuperGame up to 4 MB (also 144 KB, with RAM or
  POKEY at $4000), Absolute and Activision, with an A78 header (v1 to v4) or
  without one, by size and CRC. 121 of the 124 in the No-Intro set show a
  picture. Not yet: banked RAM and the other boards of the v4 header, and the
  high score cartridge's own menu. Name a dump without a header `.a78`.
- **Recompiled**: the code reached by a trace of scripted play and by your own
  play (`NAME.misses`); `--diff` compares the machine with the interpreter after
  every block and frame. All 124 cartridges ran 900 frames without a difference,
  a median of 99.8% of their cycles recompiled. No faster than the interpreter
  (50 to 70 times real time), as the picture and the sound take most of the time.
- **Picture and sound**: MARIA, a line at a time, in MAME's colors; the TIA and
  up to two POKEYs. NTSC and PAL. No BIOS is needed.
- **Saves**: save states (F2, F4).
- **Not yet**: light guns, paddles, keypads, the high score cartridge; its 2600
  mode (`retrocast` plays 2600 games as such).

## Controls and settings
Button 1 = B (keyboard Z), button 2 = A (X), Reset = Start (Enter), Select,
Pause = X or Y (S or A). Two players. `atari7800.ini` next to `retrocast`:
`region = auto` (the header, else "(Europe)" in the file name), `ntsc` or `pal`;
`left_difficulty` and `right_difficulty` = `a` or `b`.

## Playing and testing
```
cmake -S . -B build -DSYSTEMS=atari7800 -DTESTS=ON
cmake --build build --config Release
build/retrocast path/to/game.a78
build/atari7800_headless path/to/game.a78 --frames 900 --play --ppm last.ppm
ctest --test-dir build -C Release -R ^atari7800_
```

## Docs
- [docs/roadmap.md](docs/roadmap.md): what is open
- [docs/verification-log.md](docs/verification-log.md): what was checked, and how
