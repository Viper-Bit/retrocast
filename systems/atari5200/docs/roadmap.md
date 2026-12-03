# Atari 5200 roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Pitfall! | differs from MAME (found by hand, 2026-12-03); not yet compared with Altirra |
| 2 | Pole Position | differs from MAME (same check) |
| 3 | Flicker | some games flicker more than on the console |
| 4 | Compare many more games with Altirra, with input | the harness exists; few games have been through it |
| 5 | The trackball | trackball games can't be played |
| 6 | Players 3 and 4 | four-player games play with two |
| 7 | POKEY two-tone mode and serial I/O | not emulated |
| 8 | Keypad digits in recordings | a replay loses them |
| 9 | Atari PAM Diagnostics v2.0 | stops on a jam opcode (MAME lists it as not working too) |
| 10 | Speed of recompiled games | no faster than the interpreter |

## Done

The system was built in the phases of [#71](https://github.com/Viper-Bit/retrocast/issues/71).

| Phase | Content | Checked |
|---|---|---|
| P1-P3 | BIOS, cartridges, ANTIC, GTIA, POKEY | against MAME |
| P4 | 6502 recompiler | all 181 cartridges in lockstep for 900 frames |
| P5 | The window | |
| P6 | Save states | |
| P7, P8 | Build contract, release | |
| Later | Analog sticks, the keypad scan, ANTIC DMA cycles, GTIA mid-line writes, Altirra's palette | against Altirra |

How each was checked: [verification log](verification-log.md).
