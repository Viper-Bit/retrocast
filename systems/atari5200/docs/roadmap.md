# Atari 5200 roadmap

The system was built in the phases of
[#71](https://github.com/Viper-Bit/retrocast/issues/71); what was checked is in
the [verification log](verification-log.md). Open:

- [ ] **Cartridges that do not run**: Atari PAM Diagnostics (USA) (v2.0) stops
  on a jam opcode, in either 16 KB layout (MAME 0.289 lists it as not working).
- [ ] **Picture**: GTIA registers changed within a line; what is open against
  MAME in the verification log ("Review notes (#138)").
- [ ] **Controllers**: analog sticks, the trackball, players 3 and 4, digits in
  recordings.
- [ ] **POKEY**: two-tone mode, serial I/O.
