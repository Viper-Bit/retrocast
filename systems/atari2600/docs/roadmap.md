# Atari 2600 roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Paddles (INPT0-3) | Breakout, Kaboom!, Warlords and other paddle games can't be played |
| 2 | Compare many more games with Stella (`tools/reference/a2600_stella.py`), with input | only 5 games were compared, and River Raid's crash bug was found only by playing |
| 3 | DPC (Pitfall II) and the Starpath Supercharger | well-known games that don't load |
| 4 | Remaining cartridge schemes: FE, 3E, F0, UA, CV, DPC+, CDF | each blocks a handful of games |
| 5 | H.E.R.O.'s "POWER" O missing two pixels | a known TIA difference from Stella, not yet explained |
| 6 | Late HMOVE and other motion quirks | only the cases the unit tests cover are modelled |
| 7 | Keys for the difficulty and colour switches | some games need difficulty A |
| 8 | Compare sound with Stella | sound is checked only for coming out and for lockstep |
| 9 | Driving controller, keypads | a few games |
| 10 | SECAM palette | SECAM releases show NTSC/PAL colours |
| 11 | Recompiled share and speed over many games | not measured |
| 12 | Run the remaining NMOS opcodes against the SingleStepTests vectors | they are checked through the NES's 2A03 only |

## Done

| Milestone | Content | Exit test |
|---|---|---|
| A1 · CPU | The shared `cpu/6502` with NMOS decimal mode; the 13-bit bus | NMOS vectors for the decimal and bus-cycle opcodes (`tests/nes/test_cpu.py`) |
| A2 · Cartridges and RIOT | 2K, 4K, F8, F6, F4; Superchip, FA, E0, E7, 3F; RIOT RAM, ports, timer | `atari2600_cart_tests`, `atari2600_bus_tests` |
| A3 · Picture | Playfield, players, missiles, ball, collisions, HMOVE, RSYNC; Stella 7.0's palette, window and pixel shape | `atari2600_runtime_tests`; Stella comparison of 5 games |
| A4 · Sound | Both channels, adapted from Stella | `atari2600_runtime_tests`; lockstep samples |
| A5 · Window program | Window, headless, states, recordings | `tests/atari2600/test_recomp.py`, `test_cart.py` |
| A6 · Recompiler | Trace-driven recompiling, `--diff`, `--coverage` | `tests/atari2600/test_recomp.py`; 4 games in lockstep for 600 frames |

How each was checked: [verification log](verification-log.md).
