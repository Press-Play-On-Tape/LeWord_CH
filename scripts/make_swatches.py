#!/usr/bin/env python3
"""Writes the game's colours as swatch files, to draw the art/*.png with:

    art/palette/LeWord.clr          the Mac's colour picker (Colour Palettes tab, the
                                   menu > Open...; or copy it to ~/Library/Colors)
    art/palette/LeWord.ase          Adobe Swatch Exchange: Photoshop, Illustrator,
                                   Aseprite, Affinity, Pixelmator...
    art/palette/LeWord_Tapes.*      the same for the music menu's cassettes (Tape_*.png)
    art/palette/LeWord_Splash.*     the same for the splash's own colours (Splash_*.png)

The colours are scripts/make_art.py's (PAL, TAPE_PAL, SPLASH_PAL): change
them there and in src/utils/Palettes.h, then run this again. Colour 15, magenta, is "clear" in the PNGs.
The .clr is made with AppKit, through osascript.
"""
import pathlib
import struct
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from make_art import PAL, TAPE_PAL, SPLASH_PAL  # noqa: E402

NAMES = ["black", "dark grey", "grey", "light grey", "white", "orange", "green", "blue", "teal",
         "navy", "navy light", "forest", "forest light", "plum", "plum light", "clear"]

TAPE_NAMES = list(NAMES)
TAPE_NAMES[1], TAPE_NAMES[3], TAPE_NAMES[6] = "red", "dark red", "yellow"

SPLASH_NAMES = ["black", "white", "blue", "light blue", "red", "orange", "yellow", "dark green"]


def swatches(pal, names):
    out = [(f"{i:02d} {n}", pal[i]) for i, n in enumerate(names) if n]
    return out


def write_ase(path, title, colours):
    def utf16(s):
        s += "\0"
        return struct.pack(">H", len(s)) + s.encode("utf-16-be")

    blocks = [struct.pack(">HI", 0xC001, len(utf16(title))) + utf16(title)]
    for name, (r, g, b) in colours:
        body = utf16(name) + b"RGB " + struct.pack(">fffH", r / 255, g / 255, b / 255, 2)  # 2: normal
        blocks.append(struct.pack(">HI", 0x0001, len(body)) + body)
    blocks.append(struct.pack(">HI", 0xC002, 0))
    path.write_bytes(b"ASEF" + struct.pack(">HHI", 1, 0, len(blocks)) + b"".join(blocks))


def write_clr(path, title, colours):
    # AppKit's NSColorList, through JavaScript for Automation (osascript).
    lines = [f'l.setColorForKey($.NSColor.colorWithSRGBRedGreenBlueAlpha({r / 255:.6f}, {g / 255:.6f}, {b / 255:.6f}, 1), {n!r});'
             for n, (r, g, b) in colours]
    src = "ObjC.import('AppKit');\n" \
          f"var l = $.NSColorList.alloc.initWithName({title!r});\n" + "\n".join(lines) + "\n" \
          f"if (!l.writeToURLError($.NSURL.fileURLWithPath({str(path)!r}), null)) throw 'not written';\n"
    subprocess.run(["osascript", "-l", "JavaScript", "-e", src], check=True, capture_output=True)
    if not path.exists():
        sys.exit(f"{path} was not written")


def main():
    out = ROOT / "art" / "palette"
    out.mkdir(parents=True, exist_ok=True)
    splash_names = SPLASH_NAMES + [""] * 7 + ["clear"]
    for title, file, colours in (("LeWord", "LeWord", swatches(PAL, NAMES)),
                                 ("LeWord Tapes", "LeWord_Tapes", swatches(TAPE_PAL, TAPE_NAMES)),
                                 ("LeWord Splash", "LeWord_Splash", swatches(SPLASH_PAL, splash_names))):
        write_ase(out / f"{file}.ase", title, colours)
        write_clr(out / f"{file}.clr", title, colours)
        print(f"art/palette/{file}.ase, .clr: {len(colours)} colours")


if __name__ == "__main__":
    main()
