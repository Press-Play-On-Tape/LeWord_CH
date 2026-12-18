#!/usr/bin/env python3
"""Builds src/images/Sprites.h and Sprites.cpp, the art of LeWord on CHGame.

    python3 scripts/make_art.py            (from anywhere)

Every sprite is a PNG in art/, named as the game names it (art/Pointer.png
is Images::Pointer), at the size it is drawn on the 128 x 128 screen. Edit
them freely and run this again. A PNG may be indexed in its palette (as
scripts/convert_pokitto_art.py writes them, index 15 = clear) or RGB(A):
RGB(A) colours go to the nearest colour of the palette, and see-through
pixels, or magenta (255, 0, 255), to clear.

There are three palettes, one for each kind of screen (the screen shows 16
colours at a time, and the game loads the palette a screen needs):

    PAL          everything else (art/palette/LeWord.clr)
    TAPE_PAL     Tape_*.png, the cassettes of the music menu: PAL with three
                 colours changed, which that screen does not use
                 (art/palette/LeWord_Tapes.clr)
    SPLASH_PAL   Splash_*.png, the Press Play On Tape splash, from Regicide
                 (art/palette/LeWord_Splash.clr)

They are the same colours as src/utils/Palettes.h: change both together,
then run scripts/make_swatches.py to remake the swatch files.

The sets the game picks from by number (Images::Letters[] ...) are listed in
src/images/Images.cpp, by hand. art/sheet.png is a preview of every sprite,
4x. Each sprite is in CHGame's span4 format (sprite4(): w, h, then each
row's runs, colour 15 = clear).
"""

import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "src" / "images"
SHEET = "sheet.png"

CLEAR = 15

# The game's colours: those of the Pokitto's "duel" palette that LeWord drew
# with. Its cream (255, 243, 214) is white here, for room.
PAL = [
    (0, 0, 0),          #  0 black
    (67, 69, 73),       #  1 dark grey: a used-up key's line, the empty squares' dashes
    (98, 93, 84),       #  2 grey: the title's frames, "inactive"
    (166, 174, 186),    #  3 light grey: the keys
    (245, 247, 250),    #  4 white
    (255, 177, 8),      #  5 orange: a letter in the wrong place
    (81, 136, 34),      #  6 green: a letter in the right place
    (65, 178, 227),     #  7 blue
    (0, 107, 109),      #  8 teal
    (40, 43, 74),       #  9 navy           } the letters drifting behind,
    (58, 69, 104),      # 10 navy, light    } each in two shades
    (0, 34, 25),        # 11 forest         }
    (0, 50, 33),        # 12 forest, light  }
    (46, 16, 38),       # 13 plum           }
    (73, 40, 61),       # 14 plum, light    }
    (255, 0, 255),      # 15 clear
]

# The music menu's: the cassettes need red and yellow, and that screen draws
# no keys, no tiles and no greys.
TAPE_PAL = list(PAL)
TAPE_PAL[1] = (217, 74, 105)    # red
TAPE_PAL[3] = (95, 9, 38)       # dark red
TAPE_PAL[6] = (255, 240, 43)    # yellow

# The splash's own colours (Regicide's, which are Scrambler's, from Dark Trails).
SPLASH_PAL = [(0, 0, 0), (255, 255, 255), (0, 0, 255), (37, 155, 255), (251, 0, 61), (253, 146, 9),
              (255, 255, 10), (15, 119, 64)] + [(0, 0, 0)] * 7 + [(255, 0, 255)]


def palette_of(name):
    if name.startswith("Splash_"):
        return SPLASH_PAL
    if name.startswith("Tape_"):
        return TAPE_PAL
    return PAL


def load_png(path, pal):
    im = Image.open(path)
    if im.mode == "P":
        p = im.getpalette() or []
        if len(p) >= 45 and [tuple(p[i * 3:i * 3 + 3]) for i in range(15)] == pal[:15]:
            return [[min(im.getpixel((x, y)), CLEAR) for x in range(im.width)] for y in range(im.height)]
    im = im.convert("RGBA")
    cache = {}

    def colour(p):
        if p not in cache:
            # The nearest of all 16, so a near-magenta (an editor's colour management
            # can turn #FF00FF into #FB00FF) is still clear.
            if p[3] < 128:
                cache[p] = CLEAR
            else:
                cache[p] = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))
        return cache[p]
    return [[colour(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)]


def span4(pixels):
    """w, h, then per row: the number of runs, then each run as (length - 1) << 4 | colour."""
    h = len(pixels)
    w = len(pixels[0]) if h else 0
    out = [w, h]
    for row in pixels:
        row = list(row)
        while row and row[-1] == CLEAR:
            row.pop()
        runs = []
        i = 0
        while i < len(row):
            c = row[i]
            n = 1
            while i + n < len(row) and row[i + n] == c and n < 16:
                n += 1
            runs.append(((n - 1) << 4) | c)
            i += n
        out.append(len(runs))
        out += runs
    return out


def c_bytes(data, per_line=24):
    return "\n".join("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + per_line]) + ","
                     for i in range(0, len(data), per_line))


def main():
    pngs = sorted(p for p in ART.glob("*.png") if p.name != SHEET)
    skipped = [p.name for p in pngs if not p.stem.isidentifier()]
    if skipped:
        print("skipped (not a C name): " + ", ".join(skipped))
    pngs = [p for p in pngs if p.stem.isidentifier()]
    if not pngs:
        sys.exit("no PNGs in art/")

    sprites = [(p.stem, load_png(p, palette_of(p.stem))) for p in pngs]
    for name, px in sprites:
        if len(px[0]) > 255 or len(px) > 255:
            sys.exit(f"art/{name}.png is over 255 pixels across or down")

    h = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", "#pragma once", "",
         "#include <stdint.h>", "", "namespace Images {", ""]
    cpp = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", '#include "Sprites.h"', "",
           "namespace Images {", ""]
    total = 0
    for name, px in sprites:
        data = span4(px)
        total += len(data)
        h.append(f"    extern const uint8_t {name}[];{' ' * max(1, 28 - len(name))}// {len(px[0])} x {len(px)}")
        cpp.append(f"const uint8_t {name}[] = {{\n{c_bytes(data)}\n}};\n")
    h += ["", "}", ""]
    cpp += ["}", ""]

    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "Sprites.h").write_text("\n".join(h))
    (OUT / "Sprites.cpp").write_text("\n".join(cpp))

    # A sheet of every sprite, 4x, on grey, to look at.
    x = y = rowh = 0
    W = 300
    place = []
    for name, px in sprites:
        w, hh = len(px[0]), len(px)
        if x + w > W:
            x, y, rowh = 0, y + rowh + 3, 0
        place.append((name, px, x, y))
        x += w + 3
        rowh = max(rowh, hh)
    sheet = Image.new("RGB", (W, y + rowh), (120, 120, 120))
    for name, px, ox, oy in place:
        pal = palette_of(name)
        for yy, row in enumerate(px):
            for xx, c in enumerate(row):
                if c != CLEAR:
                    sheet.putpixel((ox + xx, oy + yy), pal[c])
    sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(ART / SHEET)
    print(f"{len(sprites)} sprites, {total} bytes. Sheet: {(ART / SHEET).relative_to(ROOT)}")


if __name__ == "__main__":
    main()
