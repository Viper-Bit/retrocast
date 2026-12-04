# Atari 2600 roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Paddle detection: Casino, Bachelor Party, Bachelorette Party and Warplock aren't found as paddle games; Activision Decathlon, Action Man, Big Bird's Egg Catch and Oscar's Trash Race probably are by mistake (Save Mary!, See Saw, Secret Agent, G.I. Joe and Birthday Mania unchecked) | missed games can't be played without the Controllers setting; a joystick game taken for a paddle one loses its stick |
| 2 | RAM and attract-mode drift from Stella, including Kool-Aid Man and Berzerk Enhanced Edition | differences in start state or timing can change the scene |
| 3 | DPC (Pitfall II) and the Starpath Supercharger | well-known games that don't load: 18 of the sweep's 21 failures |
| 4 | Remaining cartridge schemes: FE (Decathlon, Robot Tank), 3E, F0 (MegaBoy), UA, CV, DPC+, CDF; multicarts | each blocks a handful of games |
| 5 | Compare with input | the sweep runs without input, and River Raid's crash bug was found only by playing |
| 6 | H.E.R.O.'s "POWER" O missing two pixels | a known TIA difference from Stella, not yet explained |
| 7 | Late HMOVE and other motion quirks | only the cases the unit tests cover are modelled |
| 8 | Keys for the difficulty and colour switches | some games need difficulty A |
| 9 | Compare sound with Stella | sound is checked only for coming out and for lockstep |
| 10 | Blank PAL lines drawn black (0,0,0), where Stella shows PAL colour 0 (7,7,7) | barely visible; costs exact-colour scores |
| 11 | Driving controller, keypads | a few games |
| 12 | SECAM palette | SECAM releases show NTSC/PAL colours |
| 13 | Recompiled share and speed over many games | not measured |
| 14 | Run the remaining NMOS opcodes against the SingleStepTests vectors | they are checked through the NES's 2A03 only |

## Done

| Milestone | Content | Exit test |
|---|---|---|
| A1 · CPU | The shared `cpu/6502` with NMOS decimal mode; the 13-bit bus | NMOS vectors for the decimal and bus-cycle opcodes (`tests/nes/test_cpu.py`) |
| A2 · Cartridges and RIOT | 2K, 4K, F8, F6, F4; Superchip, FA, E0, E7, 3F; RIOT RAM, ports, timer | `atari2600_cart_tests`, `atari2600_bus_tests` |
| A3 · Picture | Playfield, players, missiles, ball, collisions, HMOVE, RSYNC; Stella 7.0's palette, window and pixel shape | `atari2600_runtime_tests`; Stella sweep of 841 cartridges |
| A4 · Sound | Both channels, adapted from Stella | `atari2600_runtime_tests`; lockstep samples |
| A5 · Window program | Window, headless, states, recordings | `tests/atari2600/test_recomp.py`, `test_cart.py` |
| A6 · Recompiler | Trace-driven recompiling, `--diff`, `--coverage` | `tests/atari2600/test_recomp.py`; 4 games in lockstep for 600 frames |
| Paddles | INPT0-3 charge timing and RIOT fire buttons, with analog recording and replay | Breakout, Kaboom!, Warlords |
| Picture regressions | Console switch defaults, TIA input reads and F4 startup bank | Venture, Video Checkers, Kool-Aid Man, Berzerk Enhanced Edition |
| Automatic TV standard | NTSC/PAL startup scanline detection with explicit override | Artillery Duel, River Raid, Angriff der Luftflotten, BMX Air Master |

How each was checked: [verification log](verification-log.md).
