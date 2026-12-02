# PC Engine / TurboGrafx-16

The PC Engine part of [retrocast](../../README.md): `retrocast` plays a HuCard
image (`.pce`), `pce_headless` runs one without a window, and `pcerecomp`
recompiles one (through `-DROMS`, see the
[root README](../../README.md#recompiling-a-game)).

## Status
- **CPU**: the HuC6280 (`cpu/huc6280`), which passes every SingleStepTests
  huc6280 file (640,000 tests, cycle by cycle).
- **Recompiled**: the code reached by a trace of scripted play and by your own
  play (`NAME.misses`); `--diff` compares the whole machine with the
  interpreter after every frame. All 411 HuCards of the No-Intro set ran 1,800
  frames without a difference, a median of 99.999% of their cycles recompiled.
  Bonk's Adventure runs about 36 times real time recompiled and 27 times
  interpreted (6,000 frames, gcc). Compiling a game takes up to 90 seconds and
  1 GB of memory.
- **HuCards**: up to 1 MB, the 384 KB layout, Street Fighter II's banks and
  Populous' RAM; with or without a copier's header, or with each byte's bits
  reversed. `.7z` and `.zip` files must be unpacked first.
- **Picture**: the VDC and VCE, a line at a time, at each dot clock. Compared
  with MAME in all 411 games: at frame 1200, 329 match pixel for pixel and 407
  at least 95% (398 of the pixels not black in both); at frame 2400, 307 and
  394 (385), as demos drift from MAME's. Not yet: a width or dot clock changed within a
  frame; games wider than 352 dots lose the columns past it; sprite 0 collision.
- **Sound**: the PSG, 47,727 Hz stereo.
- **Saves**: the 2 KB backup RAM of the CD-ROM unit, in `game.pce.sav` next to
  the game, one file per game. Save states (F2, F4) hold it too.
- **Not yet**: CD-ROM², SuperGrafx, the mouse.
- **Detection**: a HuCard has no header, so its size and reset vector need the
  `.pce` extension (or `--system pce`).

## Controls and settings
I = A (keyboard X), II = B (keyboard Z), Run = Start (Enter), Select. Four
players, as through a multitap. Street Fighter II' gets six-button pads: III, IV,
V, VI = Y, L, X, R (keyboard A, Q, S, W). `pce.ini` next to `retrocast`:
`region = us` (a TurboGrafx-16, which US games require and Japanese ones run on)
or `japan` (a PC Engine).

## Playing and testing
```
cmake -S . -B build -DSYSTEMS=pce -DTESTS=ON
cmake --build build --config Release
build/retrocast path/to/game.pce
build/pce_headless path/to/game.pce 1200 last.ppm --play
python -m unittest discover -s tests/pce -t .
```
`tools/pce_boot.py` compares a folder of games with MAME, `tools/pce_diff.py`
recompiles each and runs it in lockstep.

## Docs
- [docs/verification-log.md](docs/verification-log.md): what was checked, and how
