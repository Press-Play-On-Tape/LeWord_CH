#pragma once

// The art: every sprite is a PNG in art/, built into Sprites.h / Sprites.cpp
// by scripts/make_art.py. The sets the game picks from by number are here
// (Images.cpp), in the original's order.

#include "Sprites.h"

namespace Images {

    extern const uint8_t * const Letters[36];
    extern const uint8_t * const Keyboard_B[28];
    extern const uint8_t * const Keyboard_W[28];
    extern const uint8_t * const Tile_Letters[26];
    extern const uint8_t * const Digits[10];
    extern const uint8_t * const Stats[10];
    extern const uint8_t * const TitleScreen_L[18];
    extern const uint8_t * const TitleScreen_E[18];
    extern const uint8_t * const TitleScreen_W[18];
    extern const uint8_t * const TitleScreen_O[18];
    extern const uint8_t * const TitleScreen_R[18];
    extern const uint8_t * const TitleScreen_D[18];
    extern const uint8_t * const Tapes[3];

}
