# Genesis / Mega Drive roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Mid-line VDP changes | games that change scroll or colours within a line draw wrong |
| 2 | Triple Play 96 and Triple Play Gold | their cartridge maps its own ROM; they don't run |
| 3 | Phantasy Star Fukkokuban | the 68000 halts |
| 4 | Arcade Legends (black where BlastEm shows the Radica logo), The Lawnmower Man, X-Men, Side Pocket | licensed games far from BlastEm's picture early, or with RAM close to it |
| 5 | Public test ROMs: the 240p Test Suite, Nemesis' sprite tests, flamewing's 68k-bcd-verifier (Nemesis' VDP test ROM is in: 113 of 122) | the VDP and the machine are checked by self-tests and games only; licences to check first |
| 6 | Compare sound with a reference (Genesis Plus GX or a console recording) | FM matches ymfm through the shared core; the whole mix isn't compared |
| 7 | SSG-EG, CSM, the busy flag, the DAC's ladder effect | games that use them sound off |
| 8 | Interlace mode | Sonic 2's two-player mode, a few others |
| 9 | The VDP's slots: DMA fills that run while the 68000 writes, 68000 DMA through the FIFO slot by slot, exact H counter positions, the HV counter latch, the sprite attribute cache | Nemesis' VDP test ROM fails 9 of 122 on these; timing-sensitive games |
| 10 | The console's colour levels, CRAM dots, the low-pass filter | small picture and sound differences |
| 11 | Codemasters' J-Cart EEPROM | a few Codemasters games don't save |
| 12 | Mode 4 (Master System mode) | Master System games run in `retrocast` as Master System games |
| 13 | Recompiled speed | the sound chips and the Z80 take most of the time |

## Done

| Milestone | Content | Exit test |
|---|---|---|
| C1 · Z80 | Templates and interpreter (`cpu/z80`), all opcodes | SingleStepTests z80, every file |
| C2 · 68000 | Templates and interpreter (`cpu/m68k`), exceptions | SingleStepTests m68000, all 127 families |
| D1 · The machine | Memory maps, I/O, pads, Z80 bus, cartridges, TMSS, EEPROM saves | `md_tests`; 1,556 of 1,566 games start |
| D2 · VDP | Planes, window, sprites, priorities, shadow/highlight, DMA, interrupts | `md_tests`; contact sheet of a sample |
| D3 · Window program | Picture, pads, battery saves, states, recordings | |
| D4 · Sound | PSG and YM2612, stereo | `md_tests` known answers; music on the A440 grid |
| D5 · Recompiler | 68000 to C, `--diff`, misses | 8 games in lockstep for 3,000 frames; a random-instruction ROM in CI |

How each was checked: [verification log](verification-log.md). The hardware
facts: [hardware.md](hardware.md).
