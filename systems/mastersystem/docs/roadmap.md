# Master System and Game Gear roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Line-interrupt and raster timing: Micro Machines 2 (Game Gear) scrolled differently, Power Strike II and GG Aleste II apart from Emulicious by frame 600 | the licensed games furthest from Emulicious |
| 2 | Public test ROMs: ZEXALL on the console, FluBBa's VDP tests, the SMS Test Suite | the picture is checked by unit tests and games only |
| 3 | The FM sound unit | Japanese games have FM music |
| 4 | Palette changes within a frame | colours are taken at the frame's end, so raster effects are lost (Madou Monogatari A's fade) |
| 5 | Game Gear stereo (port $06) | sound is mono |
| 6 | The SMS2's 224- and 240-line modes | a few games use them |
| 7 | The light phaser, paddles | their games can't be played |
| 8 | Text and multicolour TMS9918 modes | not used by known SMS games |
| 9 | Other Korean mappers, multicart wiring | a few releases |
| 10 | The exact H counter, the BIOS | not modelled |
| 11 | A faster renderer | the only way recompiled games get faster |

## Done

| Milestone | Content | Exit test |
|---|---|---|
| S1 · The machine | Z80, cartridges and mappers, RAM and I/O, VDP mode 4 and TMS9918 modes, PSG, timing | `sms_tests`; `tests/mastersystem/test_sms.py` (four games) |
| S2 · Window program | `retrocast`, pads and Pause, cartridge RAM saves, save states | `tests/test_detect.py` |
| S3 · Recompiler | `smsrecomp`, `--diff`, `--misses`, `--coverage` | `tests/mastersystem/test_recomp.py`; 10 games for 3,000 frames |
| S4 · Game Gear | LCD, 12-bit palette, ports $00-$06, 60 Hz | `sms_tests`; four Game Gear games boot; two recompiled for 3,000 frames |

How each was checked: [verification log](verification-log.md).
