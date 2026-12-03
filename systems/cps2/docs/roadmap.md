# CPS-2 roadmap

## Remaining

In order of importance: the first item is the next one to do.

| # | What | Why it matters |
|---|---|---|
| 1 | `gigaman2` | its MCU was never dumped; nothing to do until it is |

The docs state no other open item yet. The list will be redone against
MAME, the reference for the arcade boards.

## Done

| Milestone | Content |
|---|---|
| P1 | The game table from MAME's `cps2.cpp`, the loader, decryption checked against MAME's |
| P2 | The machine and video: games reach their titles |
| P3 | Sound: QSound as on the CPS-1 |
| P4 | Every set boots (boot test), the compatibility list |
| P5 | The recompiler (68000), lockstep `--diff` |
| P6 | The scheduled MAME check covers `cps2.cpp` |
| Window | `retrocast`, save states, the site |
| Speed | Profiling pass |

Planned in [issue #67](https://github.com/Viper-Bit/retrocast/issues/67).
How each was checked: [verification-log.md](verification-log.md).
