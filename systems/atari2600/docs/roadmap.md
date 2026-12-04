# Atari 2600 roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Paddles (INPT0-3) | Breakout, Kaboom!, Warlords and other paddle games can't be played |
| 2 | Picture differences on plain 4K cartridges: Kool-Aid Man, Venture and Video Checkers (its pieces are missing at frame 600), and Berzerk Enhanced Edition | the Stella sweep's real picture bugs; find each one's first differing frame |
| 3 | RAM drift from Stella: 75 games differ in more than 10 bytes by frame 120, 41 more by frame 600 | most still look right, but the drift shows a difference in start state or timing |
| 4 | NTSC or PAL from the frame's line count, as Stella decides, not from the file name | 16 "(Europe)" cartridges run at 60 Hz and get PAL colours; names like "(Germany)" or "(Australia)" aren't seen as PAL |
| 5 | DPC (Pitfall II) and the Starpath Supercharger | well-known games that don't load: 18 of the sweep's 21 failures |
| 6 | Remaining cartridge schemes: FE (Decathlon, Robot Tank), 3E, F0 (MegaBoy), UA, CV, DPC+, CDF; multicarts | each blocks a handful of games |
| 7 | Compare with input | the sweep runs without input, and River Raid's crash bug was found only by playing |
| 8 | H.E.R.O.'s "POWER" O missing two pixels | a known TIA difference from Stella, not yet explained |
| 9 | Late HMOVE and other motion quirks | only the cases the unit tests cover are modelled |
| 10 | Keys for the difficulty and colour switches | some games need difficulty A |
| 11 | Compare sound with Stella | sound is checked only for coming out and for lockstep |
| 12 | Blank PAL lines drawn black (0,0,0), where Stella shows PAL colour 0 (7,7,7) | barely visible; costs exact-colour scores |
| 13 | Driving controller, keypads | a few games |
| 14 | SECAM palette | SECAM releases show NTSC/PAL colours |
| 15 | Recompiled share and speed over many games | not measured |
| 16 | Run the remaining NMOS opcodes against the SingleStepTests vectors | they are checked through the NES's 2A03 only |

## Done

| Milestone | Content | Exit test |
|---|---|---|
| A1 · CPU | The shared `cpu/6502` with NMOS decimal mode; the 13-bit bus | NMOS vectors for the decimal and bus-cycle opcodes (`tests/nes/test_cpu.py`) |
| A2 · Cartridges and RIOT | 2K, 4K, F8, F6, F4; Superchip, FA, E0, E7, 3F; RIOT RAM, ports, timer | `atari2600_cart_tests`, `atari2600_bus_tests` |
| A3 · Picture | Playfield, players, missiles, ball, collisions, HMOVE, RSYNC; Stella 7.0's palette, window and pixel shape | `atari2600_runtime_tests`; Stella sweep of 841 cartridges |
| A4 · Sound | Both channels, adapted from Stella | `atari2600_runtime_tests`; lockstep samples |
| A5 · Window program | Window, headless, states, recordings | `tests/atari2600/test_recomp.py`, `test_cart.py` |
| A6 · Recompiler | Trace-driven recompiling, `--diff`, `--coverage` | `tests/atari2600/test_recomp.py`; 4 games in lockstep for 600 frames |

How each was checked: [verification log](verification-log.md).
