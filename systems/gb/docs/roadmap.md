# Game Boy and Game Boy Color roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | Hi-colour pictures: games that rewrite palettes every line (Tomb Raider, Xena, Q-bert, Trouballs, Tiny Toon Adventures, NASCAR Heat) show torn lines; SameBoy draws them whole, often with identical RAM | about 60 licensed Color games below 90% of SameBoy's picture |
| 2 | A full pixel FIFO | the mealybug-tearoom tests (mid-line writes, exact fetch dots) don't match |
| 3 | Compatibility mode: the boot ROM's button palettes and the logo tilemap | some games need the tilemap; players can't pick a palette |
| 4 | Speed-switch interrupt edge cases | AGE's edge-case tests remain open |
| 5 | Recompile code run from WRAM | two sampled games run 29% and 74% recompiled |
| 6 | Catch up the PPU and APU lazily, as the NES does | recompiled games run no faster than the interpreter |
| 7 | A Color game's boot DIV; the DMG0's start position in the frame | unchecked, or known only within a test's window |
| 8 | The link cable (a serial partner) | two-player games |
| 9 | HuC3 infrared and tone generator | a few Hudson games |
| 10 | The Game Boy Camera and MBC6 (Net de Get) boards | the licensed carts that don't load |

## Done

| Milestone | Content |
|---|---|
| G1 | SM83 CPU from templates, interpreter: SingleStepTests |
| G2 | Memory map, timer, interrupts, MBC1/2/3/5/7: blargg and mooneye tests |
| G3 | PPU and the window program: dmg-acid2, mooneye PPU timing |
| G4 | Sound: blargg dmg_sound |
| G5 | Recompiler, lockstep `--diff`, hints and misses |
| G6 | Game Boy Color, compatibility mode, other models' boot states: cgb-acid2, cgb-acid-hell, cgb_sound |

How each was built: [milestones.md](milestones.md). How each was checked:
[verification-log.md](verification-log.md).
