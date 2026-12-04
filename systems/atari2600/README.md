# Atari 2600

`retrocast game.a26` plays a 2600 cartridge. `atari2600_headless` runs one
without a window, for tests. `atari2600recomp` turns one into a native
program ([recompiling](#recompiling)).

## Status

| Part | State | Notes |
|---|---|---|
| CPU (6507) | ✅ works | the shared 6502 core, NMOS decimal mode |
| Cartridges | 🟡 partial | 2K, 4K, F8, F6, F4, Superchip RAM, FA, E0, E7, 3F; no Supercharger or DPC (Pitfall II) |
| RIOT | ✅ works | RAM, ports, timer |
| Picture (TIA) | ✅ works | matches Stella 7.0 on the games compared; a few motion quirks differ |
| Sound (TIA) | ✅ works | not compared with a reference recording |
| Controllers | 🟡 partial | joystick and console switches; no paddles, driving controller or keypads |
| TV standards | 🟡 partial | NTSC and PAL; no SECAM |
| Recompiler | ✅ works | 2K to F4 cartridges; other schemes play in the emulator |

## Playing

```
cmake -S . -B build -DSYSTEMS=atari2600
cmake --build build --config Release
build/retrocast path/to/game.a26
```

The region is NTSC unless the file name has `(Europe)` or `(PAL)`.

## Controls and settings

| Key | Does |
|---|---|
| Arrow keys, X | Joystick and fire |
| Enter | Console reset |
| Right Shift | Console select |
| F5 | Reset |
| F2, F4 | Save state, load state |

Two gamepads work.

`atari2600.ini`:

| Key | Values |
|---|---|
| `mapper` | `auto`, `2k`, `4k`, `f8`, `f6`, `f4`, `f8sc`, `f6sc`, `f4sc`, `fa`, `e0`, `e7`, `3f` |
| `region` | `auto`, `ntsc`, `pal` |

`atari2600_headless game.a26` takes `--mapper`, `--region`, `--frames N`,
`--play` (scripted input), `--record FILE`, `--replay FILE`,
`--state-at F FILE`, `--load-state FILE`, `--ppm FILE`, `--diff` and
`--coverage`.

## Recompiling

See the [root guide](../../docs/recompiling.md). For the 2600:

- `systems/atari2600/games/<target>.toml` may set `region` (`ntsc`, `pal`)
  and `mapper` (`2k`, `4k`, `f8`, `f6`, `f4`).
- A program refuses another ROM, mapper or region.
- Code the trace did not find, and fetches that touch a bank hotspot, run
  in the interpreter.

## Known gaps

- Paddle games (Breakout, Kaboom!, Warlords) can't be played.
- Pitfall II, Supercharger tapes and FE-scheme games (Decathlon, Robot Tank)
  don't load or don't run right.
- A few games show a different picture from Stella: Kool-Aid Man, Venture,
  Video Checkers.
- NTSC or PAL is chosen from the file name, so some 60 Hz "(Europe)"
  cartridges get PAL colours.
- The difficulty and colour switches have no key.

The [roadmap](docs/roadmap.md) lists everything left, in order.

## Docs

| File | Content |
|---|---|
| [roadmap.md](docs/roadmap.md) | What remains, most important first; what is done |
| [verification-log.md](docs/verification-log.md) | What was checked, how, and the result |
