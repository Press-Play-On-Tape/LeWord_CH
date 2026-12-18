#!/usr/bin/env python3
"""Makes docs/cart.png, the game's picture in CHGame's visual menu (128 x 128):
the title screen (scripts/host_test/shots/02_Title.ppm, made by run.sh)
without its sound icon.

    sh scripts/host_test/run.sh && python3 scripts/make_cart.py

The menu allows 11 colours besides its own four (#FFF4D6, #808080, #000000,
#D62020: the SDK's spec/card.md), so the game's black, white and grey become
those; if there are still more than 11, the least used become the nearest of
the rest. Run it again after changing the art, or paint docs/cart.png by
hand instead (and stop running this).
"""
from collections import Counter
from pathlib import Path

from PIL import Image

from make_art import PAL

ROOT = Path(__file__).resolve().parent.parent
SHOTS = ROOT / "scripts" / "host_test" / "shots"

SOUND_ICON = (98, 99, 118, 106)         # Layout::Screen_X + 89, Screen_Y + 79: the icon's box (20 x 7)


def rgb444(c):
    """A palette colour as the screen shows it (RGB444, as the shots are)."""
    return tuple(round(v * 15 / 255) * 17 for v in c)


TO_MENU = {rgb444(PAL[0]): (0, 0, 0), rgb444(PAL[4]): (255, 244, 214), rgb444(PAL[2]): (128, 128, 128)}
MENU = set(TO_MENU.values()) | {(214, 32, 32)}


def nearest(p, colours):
    return min(colours, key=lambda c: sum((a - b) ** 2 for a, b in zip(p, c)))


def main():
    cart = Image.open(SHOTS / "02_Title.ppm").convert("RGB")

    # No sound icon: black under it.
    cart.paste((0, 0, 0), SOUND_ICON)

    cart.putdata([TO_MENU.get(p, p) for p in cart.getdata()])

    # Too many colours: the least used become the nearest of the rest, until 11 are left.
    while True:
        counts = Counter(p for p in cart.getdata() if p not in MENU)
        if len(counts) <= 11:
            break
        rare = min(counts, key=counts.get)
        into = nearest(rare, [c for c in set(cart.getdata()) if c != rare])
        print(f"  merged {rare} ({counts[rare]} px) into {into}")
        cart.putdata([into if p == rare else p for p in cart.getdata()])

    (ROOT / "docs").mkdir(exist_ok=True)
    cart.save(ROOT / "docs" / "cart.png")
    print(f"docs/cart.png: {len(set(cart.getdata()) - MENU)} colours of its own")


if __name__ == "__main__":
    main()
