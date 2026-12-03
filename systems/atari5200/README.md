# Atari 5200

The Atari 5200 part of [retrocast](../../README.md): `retrocast` plays a
cartridge, `atari5200_headless` runs one without a window, and
`atari5200recomp` recompiles one (through `-DROMS`, see the
[root README](../../README.md#recompiling-a-game)).

## Status
- **BIOS**: the console's own (2 KB, CRC `4248d3e3`; the two-port console's
  `c2ba2613` is taken too) in the game's folder or beside the program, under any
  name, also in a zip. A recompiled game needs it too.
- **Cartridges**: 4 to 32 KB, the two-chip 16 KB boards, the 40 KB Bounty Bob
  board and the 64 to 512 KB Super Carts (those with a CART header). 180 of the
  181 in the No-Intro set show a picture.
- **Recompiled**: the code reached by a trace of scripted play and by your own
  play (`NAME.misses`), but not the BIOS; `--diff` compares the machine with the
  interpreter after every block and frame. All 181 cartridges ran 900 frames
  without a difference, a median of 75% of their cycles recompiled. No faster
  than the interpreter (about 40 times real time).
- **Picture and sound**: ANTIC and GTIA; POKEY. A write to GTIA within a line
  shows from its colour clock on, a character line's font bytes are read at
  their own cycles (so a CHBASE change early in the line is the line's). ANTIC takes the CPU's cycles where the real
  one does (the Altirra Hardware Reference Manual's scan line timing): its
  fetches spread over the line, not in one block. NTSC, in MAME's colors.
- **Saves**: save states (F2, F4).
- **Not yet**: the trackball, players 3 and 4.

## Controls
Upper fire button = A (keyboard X), lower = B (Z), Start (Enter), Pause = Select
(Right Shift), `*` and `#` = L and R (Q and W), Reset = X or Y (S or A), the
keypad's digits = the keyboard's (not kept in recordings). The stick is analog,
as on the console: a gamepad's left stick moves it in proportion (kept in
recordings); the D-pad and the arrow keys push it to the ends.

**Games that need an analog stick.** Some games read where the stick is, not
which way it points: Missile Command, Kaboom!, Super Breakout and The Activision
Decathlon among them. The D-pad and the
keys can only push the stick all the way, so play these with a gamepad's left
stick. A pad's stick is much shorter than the 5200's, so its response is a
setting (`stick_response` in `atari5200.ini`, the menu's Atari 5200 tab):
squared by default, finer near the centre; linear or cubed.

## Playing and testing
```
cmake -S . -B build -DSYSTEMS=atari5200 -DTESTS=ON
cmake --build build --config Release
build/retrocast path/to/game.a52
build/atari5200_headless path/to/5200.rom path/to/game.a52 900 --play --ppm last.ppm
ctest --test-dir build -C Release -R ^atari5200_
```

Against MAME: `tools/a5200_mame.py GAME.a52 SCRIPT OUT --bios 5200.rom
--headless build/atari5200_headless --mame MAME_DIR` runs a game in MAME's
`a5200` and in ours with the same input script (`atari5200_headless --script`:
`FRAME LENGTH INPUT [VALUE]` lines, `snap F ...`) and compares the pictures at
the snap frames; `OUT/sheet_NNNNN.png` shows ours beside MAME's.

## Docs
- [docs/roadmap.md](docs/roadmap.md): what is open
- [docs/verification-log.md](docs/verification-log.md): what was checked, and how
