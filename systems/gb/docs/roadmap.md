# Game Boy and Game Boy Color roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 2 | A full pixel FIFO, with double-speed dot alignment (after SameBoy's `Core/display.c`) | the mealybug-tearoom tests and Gambatte's window, sprite and mode-3 STAT tests (mid-line writes, exact fetch dots) don't match |
| 3 | SameSuite's sound tests | most of its APU channel tests fail on CGB-E |
| 4 | Compatibility mode: the boot ROM's button palettes and the logo tilemap | some games need the tilemap; players can't pick a palette |
| 5 | Speed-switch interrupt edge cases | AGE's edge-case tests remain open |
| 6 | Recompile code run from WRAM | two sampled games run 29% and 74% recompiled |
| 7 | Catch up the PPU and APU lazily, as the NES does | recompiled games run no faster than the interpreter |
| 8 | A Color game's boot DIV; the DMG0's start position in the frame | unchecked, or known only within a test's window |
| 9 | The link cable (a serial partner) | two-player games |
| 10 | HuC3 infrared and tone generator | a few Hudson games |
| 11 | The Game Boy Camera and MBC6 (Net de Get) boards | the licensed carts that don't load |

## Done

| Milestone | Content |
|---|---|
| G1 | SM83 CPU from templates, interpreter: SingleStepTests |
| G2 | Memory map, timer, interrupts, MBC1/2/3/5/7: blargg and mooneye tests |
| G3 | PPU and the window program: dmg-acid2, mooneye PPU timing |
| G4 | Sound: blargg dmg_sound |
| G5 | Recompiler, lockstep `--diff`, hints and misses |
| G6 | Game Boy Color, compatibility mode, other models' boot states: cgb-acid2, cgb-acid-hell, cgb_sound |

CGB hi-colour palette streaming and Trouballs' boot-time VRAM probe are
covered in the [verification log](verification-log.md).

How each was built: [milestones.md](milestones.md). How each was checked:
[verification-log.md](verification-log.md).
