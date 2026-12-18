#!/usr/bin/env python3
"""Made the first art/*.png from the Pokitto original's pictures.

    python3 scripts/convert_pokitto_art.py            write the PNGs not yet in art/
    python3 scripts/convert_pokitto_art.py --force    write them all again (your edits are lost)
    python3 scripts/convert_pokitto_art.py Pointer    write the ones named again

The Pokitto's pictures (original/src/images/**/*.h) are 8 bits a pixel, in
its 256-colour "duel" palette (original/src/utils/DuelPalette.h), 0xFF clear.
Each colour the game used becomes one of make_art.py's palettes (MAP and
TAPE_MAP below); the PNGs are indexed in that palette, index 15 clear.
LeWord's Pokitto screen was 110 x 88, so nothing is shrunk.

It also makes the pictures the Pokitto drew with its font, so that every
graphic is a PNG you can edit:

    Letter_A ... Letter_Z   the letters on the guess squares (6 x 7)
    Digit_0 ... Digit_9     the figures of the statistics (6 x 7)
    NoWords_EN, NoWords_FR  "no word list on the SD card", on the title

and the splash's pictures are copied from Regicide (../Regicide_CH/art).
It never overwrites a PNG already in art/ unless named or --force.
"""

import argparse
import re
import shutil
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from make_art import PAL, TAPE_PAL, SPLASH_PAL, CLEAR, palette_of  # noqa: E402

ART = ROOT / "art"
SRC = ROOT / "original" / "src" / "images"
REGICIDE = ROOT.parent / "Regicide_CH" / "art"

# The duel colours LeWord drew with, and what each is in PAL.
MAP = {0x00: 0, 0x02: 1, 0x08: 2, 0x05: 3, 0x07: 4, 0x0F: 4, 0xFC: 5, 0x35: 6, 0x3D: 7, 0x73: 8,
       0x28: 9, 0x29: 10, 0x30: 11, 0x31: 12, 0x68: 13, 0x69: 14}

# The cassettes', in TAPE_PAL.
TAPE_MAP = {0x00: 0, 0x07: 4, 0x08: 2, 0x2B: 2, 0x38: 9, 0x3D: 7, 0x59: 14, 0x73: 8, 0x75: 12,
            0x80: 3, 0x93: 1, 0xAA: 2, 0xFC: 5, 0xFE: 6}

# art name: the original's file (under original/src/images).
PICTURES = {}
for i in range(1, 29):
    PICTURES[f"Keyboard_B_{i:02d}"] = f"black/Keyboard_B_{i:02d}.h"
    PICTURES[f"Keyboard_W_{i:02d}"] = f"white/Keyboard_W_{i:02d}.h"
for n in ("Correct_EN", "Correct_FR", "InvalidWord_EN", "InvalidWord_EN_Hanski", "InvalidWord_FR",
          "TooManyAttempts_EN", "TooManyAttempts_FR", "Quit_EN", "Quit_FR", "Pointer"):
    PICTURES[n] = f"{n}.h"
for n in ("Statistics_EN", "Statistics_FR", "Statistics_Header_EN", "Statistics_Header_FR", "Statistics_Vert"):
    PICTURES[n] = f"statistics/{n}.h"
for i in range(10):
    PICTURES[f"Stats_{i:02d}"] = f"statistics/Stats_{i:02d}.h"
PICTURES["TitleScreen_Lower"] = "title/TitleScreen_Lower.h"
PICTURES["TitleScreen_Lower_Inactive"] = "title/TitleScreen_Lower_Inactive.h"
for c in "LEWORD":
    for i in range(4):
        PICTURES[f"TitleScreen_{c}_{i:02d}"] = f"title/TitleScreen_{c}_{i:02d}.h"
for c in "XY":
    for i in range(4, 10):
        PICTURES[f"TitleScreen_{c}_{i:02d}"] = f"title/TitleScreen_{c}_{i:02d}.h"
for s in ("Both", "Music", "None", "SFX"):
    for k in ("Inactive", "White"):
        PICTURES[f"Sound_{s}_{k}"] = f"title/Sound_{s}_{k}.h"
for size in ("Large", "Medium", "Small"):
    for c in "ABCD":
        for i in range(3):
            PICTURES[f"{size}_{c}_Colour_{i:02d}"] = f"background/{size}_{c}_Colour_{i:02d}.h"
for colour in ("Green", "Red", "Blue"):
    PICTURES[f"Tape_{colour}"] = f"tapes/{colour}Tape_Shadow.h"
PICTURES["Tape_ArrowLeft"] = "tapes/ArrowLeft.h"
PICTURES["Tape_ArrowRight"] = "tapes/ArrowRight.h"

SPLASH = ("Splash_PPOT", "Splash_Arrow", "Splash_Spindle")


# --- The tiles' letters and the statistics' figures: 5 x 7, drawn bold (6 x 7). ---

GLYPHS = {
    "A": ".###. #...# #...# ##### #...# #...# #...#",
    "B": "####. #...# #...# ####. #...# #...# ####.",
    "C": ".###. #...# #.... #.... #.... #...# .###.",
    "D": "####. #...# #...# #...# #...# #...# ####.",
    "E": "##### #.... #.... ####. #.... #.... #####",
    "F": "##### #.... #.... ####. #.... #.... #....",
    "G": ".###. #...# #.... #.### #...# #...# .####",
    "H": "#...# #...# #...# ##### #...# #...# #...#",
    "I": ".###. ..#.. ..#.. ..#.. ..#.. ..#.. .###.",
    "J": "..### ...#. ...#. ...#. #..#. #..#. .##..",
    "K": "#...# #..#. #.#.. ##... #.#.. #..#. #...#",
    "L": "#.... #.... #.... #.... #.... #.... #####",
    "M": "#...# ##.## #.#.# #.#.# #...# #...# #...#",
    "N": "#...# ##..# #.#.# #..## #...# #...# #...#",
    "O": ".###. #...# #...# #...# #...# #...# .###.",
    "P": "####. #...# #...# ####. #.... #.... #....",
    "Q": ".###. #...# #...# #...# #.#.# #..#. .##.#",
    "R": "####. #...# #...# ####. #.#.. #..#. #...#",
    "S": ".###. #...# #.... .###. ....# #...# .###.",
    "T": "##### ..#.. ..#.. ..#.. ..#.. ..#.. ..#..",
    "U": "#...# #...# #...# #...# #...# #...# .###.",
    "V": "#...# #...# #...# #...# #...# .#.#. ..#..",
    "W": "#...# #...# #...# #.#.# #.#.# ##.## #...#",
    "X": "#...# #...# .#.#. ..#.. .#.#. #...# #...#",
    "Y": "#...# #...# .#.#. ..#.. ..#.. ..#.. ..#..",
    "Z": "##### ....# ...#. ..#.. .#... #.... #####",
    "0": ".###. #...# #..## #.#.# ##..# #...# .###.",
    "1": "..#.. .##.. ..#.. ..#.. ..#.. ..#.. .###.",
    "2": ".###. #...# ....# ..##. .#... #.... #####",
    "3": ".###. #...# ....# ..##. ....# #...# .###.",
    "4": "...#. ..##. .#.#. #..#. ##### ...#. ...#.",
    "5": "##### #.... ####. ....# ....# #...# .###.",
    "6": ".###. #.... #.... ####. #...# #...# .###.",
    "7": "##### ....# ...#. ..#.. .#... .#... .#...",
    "8": ".###. #...# #...# .###. #...# #...# .###.",
    "9": ".###. #...# #...# .#### ....# ....# .###.",
}


def glyph(ch, colour=4):
    rows = GLYPHS[ch].split()
    out = []
    for r in rows:
        bits = [c == "#" for c in r] + [False]
        bold = [bits[i] or (i > 0 and bits[i - 1]) for i in range(6)]      # each column and the one after
        out.append([colour if b else CLEAR for b in bold])
    return out


# --- CHGame's 3 x 5 font (the library's Draw.cpp; Press Play On Tape's), for the messages. ---

F35 = [
    (0x00, 0x17, 0x00), (0x03, 0x00, 0x03), (0x1F, 0x0A, 0x1F), (0x12, 0x1F, 0x09), (0x19, 0x04, 0x13), (0x0A, 0x15, 0x1A),
    (0x00, 0x03, 0x00), (0x00, 0x0E, 0x11), (0x11, 0x0E, 0x00), (0x0A, 0x04, 0x0A), (0x04, 0x0E, 0x04), (0x20, 0x10, 0x00),
    (0x04, 0x04, 0x04), (0x00, 0x10, 0x00), (0x18, 0x06, 0x01), (0x1F, 0x11, 0x1F), (0x12, 0x1F, 0x10), (0x1D, 0x15, 0x17),
    (0x11, 0x15, 0x1F), (0x07, 0x04, 0x1F), (0x17, 0x15, 0x1D), (0x1F, 0x15, 0x1D), (0x01, 0x01, 0x1F), (0x1F, 0x15, 0x1F),
    (0x17, 0x15, 0x1F), (0x0A, 0x00, 0x00), (0x20, 0x1A, 0x00), (0x04, 0x0A, 0x11), (0x0A, 0x0A, 0x0A), (0x11, 0x0A, 0x04),
    (0x02, 0x29, 0x06), (0x00, 0x00, 0x00), (0x1F, 0x05, 0x1F), (0x1F, 0x15, 0x1B), (0x1F, 0x11, 0x11), (0x1F, 0x11, 0x0E),
    (0x1F, 0x15, 0x11), (0x1F, 0x05, 0x01), (0x1F, 0x11, 0x1D), (0x1F, 0x04, 0x1F), (0x00, 0x1F, 0x00), (0x10, 0x10, 0x1F),
    (0x1F, 0x04, 0x1B), (0x1F, 0x10, 0x10), (0x1F, 0x06, 0x1F), (0x1F, 0x01, 0x1F), (0x1F, 0x11, 0x1F), (0x1F, 0x05, 0x07),
    (0x1F, 0x31, 0x1F), (0x1F, 0x05, 0x1B), (0x17, 0x15, 0x1D), (0x01, 0x1F, 0x01), (0x1F, 0x10, 0x1F), (0x0F, 0x10, 0x0F),
    (0x1F, 0x0C, 0x1F), (0x1B, 0x04, 0x1B), (0x07, 0x1C, 0x07), (0x19, 0x15, 0x13),
]


def text35(lines, colours):
    """Lines of capitals, each centred, 7 pixels apart, in the 3 x 5 font."""
    width = max(len(s) * 4 - 1 for s in lines)
    px = [[CLEAR] * width for _ in range(len(lines) * 7 - 2)]
    for n, (s, c) in enumerate(zip(lines, colours)):
        x0 = (width - (len(s) * 4 - 1)) // 2
        for k, ch in enumerate(s):
            if ch == " ":
                continue
            cols = F35[ord(ch) - ord("!")]
            for i in range(3):
                for r in range(5):
                    if cols[i] >> r & 1:
                        px[n * 7 + r][x0 + k * 4 + i] = c
    return px


MESSAGES = {
    "NoWords_EN": (["NO ENGLISH WORD LIST", "COPY THE LEWORD FOLDER", "TO THE SD CARD"], [5, 4, 4]),
    "NoWords_FR": (["PAS DE LISTE FRANCAISE", "COPIEZ LE DOSSIER LEWORD", "SUR LA CARTE SD"], [5, 4, 4]),
}


# --- Writing ----------------------------------------------------------------------

def duel():
    s = (ROOT / "original" / "src" / "utils" / "DuelPalette.h").read_text()
    v = [int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]+", s)]
    return [tuple(v[i * 3:i * 3 + 3]) for i in range(256)]


def load_h(path):
    t = path.read_text()
    body = t[t.index("{") + 1:t.rindex("}")]
    nums = [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\d+", body)]
    w, h = nums[0], nums[1]
    px = nums[2:2 + w * h]
    if len(px) != w * h:
        sys.exit(f"{path}: {len(px)} pixels, not {w} x {h}")
    return [px[y * w:(y + 1) * w] for y in range(h)]


def save_indexed(name, px):
    pal = palette_of(name)
    im = Image.new("P", (len(px[0]), len(px)))
    im.putpalette([v for c in pal for v in c] + [0] * (768 - 48))
    im.putdata([c for row in px for c in row])
    im.save(ART / f"{name}.png", transparency=CLEAR)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("names", nargs="*", help="only these (art names, without .png)")
    ap.add_argument("--force", action="store_true", help="overwrite PNGs already in art/")
    args = ap.parse_args()

    ART.mkdir(exist_ok=True)
    pal256 = duel()
    wanted = set(args.names)

    def write(name):
        if wanted and name not in wanted:
            return False
        if (ART / f"{name}.png").exists() and not args.force and name not in wanted:
            return False
        return True

    n = 0
    for name, src in PICTURES.items():
        if not write(name):
            continue
        table = TAPE_MAP if name.startswith("Tape_") else MAP
        pal = palette_of(name)
        rows = load_h(SRC / src)
        out = []
        for row in rows:
            line = []
            for p in row:
                if p == 0xFF:
                    line.append(CLEAR)
                elif p in table:
                    line.append(table[p])
                else:
                    rgb = pal256[p]
                    line.append(min(range(15), key=lambda i: sum((a - b) ** 2 for a, b in zip(rgb, pal[i]))))
                    print(f"  {name}: colour {p:#04x} {rgb} is not mapped; nearest {line[-1]}")
            out.append(line)
        save_indexed(name, out)
        n += 1

    for ch in GLYPHS:
        name = f"Letter_{ch}" if ch.isalpha() else f"Digit_{ch}"
        if write(name):
            save_indexed(name, glyph(ch))
            n += 1

    for name, (lines, colours) in MESSAGES.items():
        if write(name):
            save_indexed(name, text35(lines, colours))
            n += 1

    for name in SPLASH:
        if write(name):
            if not (REGICIDE / f"{name}.png").exists():
                sys.exit(f"{REGICIDE / name}.png is missing")
            shutil.copy(REGICIDE / f"{name}.png", ART / f"{name}.png")
            n += 1

    print(f"{n} PNGs written to art/")


if __name__ == "__main__":
    main()
