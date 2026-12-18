#!/usr/bin/env python3
"""Checks and tidies the word lists the game reads from the SD card:

    sdcard/LEWORD/ENGLISH.TXT
    sdcard/LEWORD/FRENCH.TXT

    python3 scripts/make_words.py              tidy the lists in place
    python3 scripts/make_words.py --original   make them again from the Pokitto's
                                               original/music/LeWord00.img and 01.img

Each list is plain text, one word to a line, five capitals after a mark:

    1ABOUT      1: the game may choose it as the answer, and you may guess it
    2ABAFT      2: you may guess it, but it is never the answer

A line that is just a word (ABOUT) is taken as 1. Edit them in any text
editor, then run this. It puts them in alphabetical order (the game looks a
guess up by halving the list, so the order matters), turns lower case into
capitals, drops repeated words, and stops at any line that is not a
five-letter word of A to Z (French accents included: write ETAIT, not ÉTAIT).
The game reads either line ending, but every line must have the same one, so
this writes them all as \\n.

Copy the LEWORD folder to the top level of the SD card.
"""

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "sdcard" / "LEWORD"
LISTS = {"ENGLISH.TXT": "LeWord00.img", "FRENCH.TXT": "LeWord01.img"}


def from_img(path):
    data = path.read_bytes()
    if len(data) % 6:
        sys.exit(f"{path}: not 6-byte records")
    return [data[i:i + 6].decode("ascii") for i in range(0, len(data), 6)]


def read_list(path):
    out = []
    for n, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        line = line.strip().upper()
        if not line or line.startswith("#"):
            continue
        if len(line) == 5:
            line = "1" + line
        if len(line) != 6 or line[0] not in "12" or not all("A" <= c <= "Z" for c in line[1:]):
            sys.exit(f"{path.relative_to(ROOT)}, line {n}: {line!r} is not a mark (1 or 2) and five letters A-Z")
        out.append(line)
    return out


def tidy(records):
    best = {}
    for r in records:
        word, mark = r[1:], r[0]
        # A word listed twice is an answer if either line says so.
        best[word] = min(mark, best.get(word, "2"))
    return [best[w] + w for w in sorted(best)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--original", action="store_true", help="make the lists from original/music/*.img")
    args = ap.parse_args()

    OUT.mkdir(parents=True, exist_ok=True)
    for name, img in LISTS.items():
        path = OUT / name
        if args.original:
            records = from_img(ROOT / "original" / "music" / img)
        elif path.exists():
            records = read_list(path)
        else:
            sys.exit(f"{path.relative_to(ROOT)} is missing: run with --original to make it")
        words = tidy(records)
        answers = sum(1 for w in words if w[0] == "1")
        if answers == 0:
            sys.exit(f"{name}: no word is marked 1, so the game has nothing to choose")
        path.write_bytes("".join(w + "\n" for w in words).encode("ascii"))
        print(f"{path.relative_to(ROOT)}: {len(words)} words, {answers} of them answers")


if __name__ == "__main__":
    main()
