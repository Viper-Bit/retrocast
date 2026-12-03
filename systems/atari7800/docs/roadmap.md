# Atari 7800 roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Compare many games with A7800, with input | the reference; only palettes and loading have been compared so far |
| 2 | Light gun | Alien Brigade, Barnyard Blaster, Meltdown can't be played |
| 3 | Banked RAM and the other v4-header boards | some homebrew and later releases |
| 4 | The high score cartridge | scores aren't kept |
| 5 | POKEY two-tone mode and serial I/O | not emulated |
| 6 | Paddles, keypads | a few games |
| 7 | Pole Position II (Beta) | stays blank, with the BIOS too |
| 8 | Atari 7800 Development Card | stops on a jam opcode (MAME lists it as not working too) |
| 9 | Speed of recompiled games | no faster than the interpreter |

## Done

The system was built in the phases of [#71](https://github.com/Viper-Bit/retrocast/issues/71).

| Phase | Content | Checked |
|---|---|---|
| P1-P3 | Cartridges, MARIA, TIA and POKEY sound | against MAME |
| P4 | 6502 recompiler | all 124 cartridges in lockstep for 900 frames |
| P5 | The window | |
| P6 | Save states | |
| P7, P8 | Build contract, release | |
| Later | Cartridge boards, headerless dumps, A7800's palettes | against A7800 |

How each was checked: [verification log](verification-log.md).
