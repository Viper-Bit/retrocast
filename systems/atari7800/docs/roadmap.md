# Atari 7800 roadmap

The system was built in the phases of
[#71](https://github.com/Viper-Bit/retrocast/issues/71); what was checked is in
the [verification log](verification-log.md). Open:

- [ ] **Cartridges that do not run**: Atari 7800 Development Card (USA) stops on
  a jam opcode at `$C002` (MAME 0.289 lists it as not working); Pole Position II
  (USA) (Beta) stays blank, with the BIOS too.
- [ ] **Boards**: banked RAM and the other boards of the v4 header; the high
  score cartridge.
- [ ] **Controllers**: light gun, paddles, keypads.
- [ ] **POKEY**: two-tone mode, serial I/O.
