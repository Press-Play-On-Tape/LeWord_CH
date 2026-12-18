#!/bin/sh
# Plays LeWord on this computer (not the board): checks the SD card's word
# lists through the game's own code, then an autopilot through every screen,
# saving a frame of each to scripts/host_test/shots/*.ppm (and .png, 2x, if
# python3 has Pillow).
#
#     sh scripts/host_test/run.sh          (from anywhere)
#
# inc/ stands in for the CHGame, CHGfx and CHSd libraries, enough to see the
# layout; the card's files are sdcard/LEWORD/*.TXT.
set -e
cd "$(dirname "$0")"
rm -rf shots; mkdir -p shots
clang++ -std=c++17 -O1 -g -fsanitize=undefined -fno-sanitize-recover=undefined -Wno-everything \
    -Iinc -I../.. main.cpp $(find ../../src -name '*.cpp') -o leword_host
./leword_host
python3 -c "
import glob
from PIL import Image
for p in glob.glob('shots/*.ppm'): Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + '.png')
" 2>/dev/null || true
