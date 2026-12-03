# NES and Famicom Disk System roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | The last licensed boards: 96 (Oeka Kids), 105 and 555 (Nintendo World Championships), 547 (VRC5) | the only licensed games that don't load |
| 2 | Test ROMs still open: `sprdma_and_dmc_dma`, `double_2007_read`, `mmc3_test_2` #6 (MMC3 rev A) | known timing differences, 1-2 clocks |
| 3 | The Datach barcode reader | Datach games run, but cards can't be scanned |
| 4 | FDS: Jingorou stays black, Graphic Editor Hokusai jams | unlicensed disks |
| 5 | Marked shortcuts: PAL CPU/PPU phase and OAM refresh, MMC5 PCM read mode, the 5B's compression, VRC6 banking modes other than 0 | approximations, noted in the code |
| 6 | Unlicensed and pirate boards | the long tail: 15% of the whole set |
| 7 | FDS sound speed | its channel and low-pass every cycle cost the most in FDS games |

## Done

| Milestone | Content |
|---|---|
| M0 | Repo, CMake, CI |
| M1 | Opcode table, iNES parser, decoder |
| M2 | Reference interpreter: nestest, SingleStepTests |
| M3 | PPU, NROM, video: 52 test ROMs |
| M4 | Controllers, recordings |
| M5 | Recompiler, lockstep `--diff`; speed |
| M6 | APU, sound, DMA |
| M7 | 74 mappers, the bank-aware recompiler |
| M8 | Recompiler in C, auto hints, save states, frontend |
| M9 | Expansion sound: Namco 163, MMC5, 5B, VRC6, VRC7 |
| M10 | PAL and Dendy |
| M11 | Famicom Disk System, recompiled |
| Speed | Profiling passes |

How each was built: [milestones.md](milestones.md). How each was checked:
[verification-log.md](verification-log.md).
