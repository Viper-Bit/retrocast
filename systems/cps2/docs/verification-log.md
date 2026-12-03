# CPS-2 verification log

What was checked, how, and the result. Newest first.

## 2026-12-04 · Docs on the template
- README rewritten to the system template (status table, playing, controls, recompiling, known gaps); roadmap added with *Remaining* in order of importance and *Done*.
- Remaining holds only the open items the docs already stated; to be redone against MAME.
- Every relative link in the README and roadmap checked to resolve to a file and heading.

Docs: [README](../README.md), [roadmap](roadmap.md)

## 2026-12-02 · Speed
- The scroll layers are drawn a tile row at a time (4 plane bytes to 8 pens through a table) instead of working out each pixel's tile; objects are sorted onto their lines once per render call instead of scanning all 1024 on every line; colours come from a table of all 65,536 palette words.
- Q-Sound's filter runs in two straight passes over its delay line, and silent voices are not mixed.
- All 287 sets of the folder ran 600 frames and the coin-and-fight script (`CPS2_PLAY=fight`) on `main` and on this change: the 270 that run give the same frame after every render and the same sound sample after every sample (hashed); the other 17 do not run on either.
- The median set runs 2.83 times as fast (2.43 to 3.51).
- Recompiled `ssf2t`, `sfa3`, `mvsc`, `19xx` and `progear` went from 5 to 6 times real time to 16 to 20 (MAME 0.289 `-bench`:
- 21 to 25); drawing takes 7 to 11 times less time, sound about 1.8 times less.
- The CPUs are now most of what is left.
- `dino`, `punisher`, `wof`, `slammast` and `mbombrd` (CPS-1, Q-Sound) give the same sound for 3,000 frames.
- Hand-written SIMD kernels (SSE4.1, AVX2) were tried as well and added only 3 to 10%, so they are left out.

Docs: [Status](../README.md#status)

## 2026-11-28 · Window and site
- The combined SDL build detected `ssf2.zip`, ran 120 frames, and wrote a 128-byte EEPROM file.
- The compatibility asset contains 44 thumbnails and results for all 324 sets.

Docs: [Frontend and site](https://github.com/Viper-Bit/retrocast/pull/96)

## 2026-11-28 · P6
- Regenerating from MAME 0.289 reported no changes.
- A controlled CRC change reported the affected set and region.
- The staged Windows release runner passed the 10-second boot probe for `ssf2`.

Docs: [Scheduled MAME check](../../../.github/workflows/mame-cps2.yml)

## 2026-11-28 · P5
- Interpreter lockstep passed from reset into scripted gameplay for `ssf2`, `ssf2u`, and `ssf2ud`.
- Compared machine state every 16 scanlines and at input boundaries.
- Native 68000 clock coverage was 98.75%, 98.76%, and 89.38%, respectively.
- The keyless `gigaman2` bootleg remains blocked by its undumped MCU.

Docs: [Recompiler workflow](../README.md#recompiling)

## 2026-11-28 · P4
- The bounded headless probe requires changing, non-uniform video and a running 68000.

Docs: [Compatibility list](compatibility.md)

## 2026-11-28 · P3
- Both sets produced stereo gameplay output.
- The first 756 `ssf2` QSound bus writes matched MAME 0.289.
- First audible output was within 5 ms.
- Later writes diverged and the captures used different rates.

Docs: [QSound](https://github.com/Viper-Bit/retrocast/pull/92)

## 2026-11-28 · P2
- `ssf2` and `ssf2u` reached a playable round using scripted controls.
- One title-sequence frame per set matched MAME 0.289 after alignment.
- Continuous frame comparison remains open.

Docs: [Machine and video](https://github.com/Viper-Bit/retrocast/pull/91)

## 2026-11-28 · P1
- MAME 0.289 opcode hashes matched for `ssf2` and `ssf2u`.
- The C loader assembled 323 catalog sets.
- Region CRCs matched the provisional loader for `ssf2`, `ssf2u`, `progear`, and `vsav2`.

Docs: [Decryptor](https://github.com/Viper-Bit/retrocast/pull/89), [loader](https://github.com/Viper-Bit/retrocast/pull/90)
