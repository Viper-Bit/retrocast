"""The Atari 2600 palettes of systems/atari2600/runtime/palette.c, from
Stella 7.0's PaletteHandler.cxx: its Standard NTSC and PAL tables through
adjustedPalette() with every setting neutral (gamma 1.1333, contrast 256,
brightness 0.5, the hue/saturation transform), in float32 as Stella does.

    python tools/gen/a2600_palette.py PaletteHandler.cxx

(https://github.com/stella-emu/stella/blob/7.0/src/common/PaletteHandler.cxx)
Prints the two C tables; paste them over palette.c's.
"""
import re
import sys

import numpy as np

F = np.float32


def table(src, name):
    body = src[src.index("PaletteHandler::%s = {" % name):]
    body = body[:body.index("};")]
    if "#else" in body:  # the PAL table keeps an old version under #if 0
        body = body[body.index("#else"):body.index("#endif")]
    body = re.sub(r"//[^\n]*", "", body)
    values = [int(v, 16) for v in re.findall(r"0x([0-9a-fA-F]{6})", body)]
    assert len(values) == 128, (name, len(values))
    return values


def adjust(rgb):
    su, sw = F(1), F(0)  # S = 1, H = 0
    r, g, b = (F((rgb >> s) & 255) for s in (16, 8, 0))
    rr = (F(.299) + F(.701) * su + F(.168) * sw) * r + (F(.587) - F(.587) * su + F(.330) * sw) * g + (F(.114) - F(.114) * su - F(.497) * sw) * b
    gg = (F(.299) - F(.299) * su - F(.328) * sw) * r + (F(.587) + F(.413) * su + F(.035) * sw) * g + (F(.114) - F(.114) * su + F(.292) * sw) * b
    bb = (F(.299) - F(.300) * su + F(1.25) * sw) * r + (F(.587) - F(.588) * su - F(1.05) * sw) * g + (F(.114) + F(.886) * su - F(.203) * sw) * b
    out = 0
    for c in (rr, gg, bb):
        i = int(min(max(c, F(0)), F(255)))
        v = int(np.power(F(i) * F(1 / 255), F(1.1333)) * F(256) + F(0.5))
        out = out << 8 | min(max(v, 0), 255)
    return out


def main():
    src = open(sys.argv[1], encoding="utf-8").read()
    for ours, theirs in (("ntsc", "ourNTSCPalette"), ("pal", "ourPALPalette")):
        values = [adjust(v) for v in table(src, theirs)]
        print("static const uint32_t %s[128] = {" % ours)
        for i in range(0, 128, 8):
            print("    " + " ".join("0x%06x," % v for v in values[i:i + 8]))
        print("};")


if __name__ == "__main__":
    main()
